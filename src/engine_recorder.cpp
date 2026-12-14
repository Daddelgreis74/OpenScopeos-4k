#include "engine_recorder.hpp"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

uint32_t crc32_mpeg(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]) << 24;
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x80000000u) ? ((crc << 1) ^ 0x04C11DB7u) : (crc << 1);
        }
    }
    return crc;
}

class TsMuxer {
public:
    explicit TsMuxer(FILE* fp) : fp_(fp) {}

    void write_pat_pmt() {
        uint8_t pat[188];
        std::memset(pat, 0xFF, sizeof(pat));
        pat[0] = 0x47; pat[1] = 0x40; pat[2] = 0x00;
        pat[3] = static_cast<uint8_t>(0x10 | (cc_pat_++ & 0x0F));
        pat[4] = 0x00; // pointer_field
        uint8_t* s = pat + 5;
        s[0] = 0x00; // table_id PAT
        s[1] = 0xB0; s[2] = 0x0D;
        s[3] = 0x00; s[4] = 0x01; // TS id
        s[5] = 0xC1; s[6] = 0x00; s[7] = 0x00;
        s[8] = 0x00; s[9] = 0x01; // program 1
        s[10] = 0xF0; s[11] = 0x00; // PID 0x1000
        uint32_t crc = crc32_mpeg(s, 12);
        s[12] = static_cast<uint8_t>(crc >> 24);
        s[13] = static_cast<uint8_t>(crc >> 16);
        s[14] = static_cast<uint8_t>(crc >> 8);
        s[15] = static_cast<uint8_t>(crc);
        std::fwrite(pat, 1, 188, fp_);

        uint8_t pmt[188];
        std::memset(pmt, 0xFF, sizeof(pmt));
        pmt[0] = 0x47; pmt[1] = 0x50; pmt[2] = 0x00;
        pmt[3] = static_cast<uint8_t>(0x10 | (cc_pmt_++ & 0x0F));
        pmt[4] = 0x00;
        s = pmt + 5;
        s[0] = 0x02; // table_id PMT
        s[1] = 0xB0; s[2] = 0x12;
        s[3] = 0x00; s[4] = 0x01; // program 1
        s[5] = 0xC1; s[6] = 0x00; s[7] = 0x00;
        s[8] = 0xE1; s[9] = 0x00; // PCR PID 0x0100
        s[10] = 0xF0; s[11] = 0x00;
        s[12] = 0x1B; // H.264 stream type
        s[13] = 0xE1; s[14] = 0x00; // PID 0x0100
        s[15] = 0xF0; s[16] = 0x00;
        crc = crc32_mpeg(s, 17);
        s[17] = static_cast<uint8_t>(crc >> 24);
        s[18] = static_cast<uint8_t>(crc >> 16);
        s[19] = static_cast<uint8_t>(crc >> 8);
        s[20] = static_cast<uint8_t>(crc);
        std::fwrite(pmt, 1, 188, fp_);
    }

    void write_video_au(const uint8_t* data, size_t len, uint64_t pts_us, bool keyframe) {
        if (keyframe || (au_count_ % 30 == 0)) write_pat_pmt();
        au_count_++;

        uint64_t pts90 = (pts_us * 90ULL) / 1000ULL;
        uint8_t pes_hdr[14];
        pes_hdr[0] = 0x00; pes_hdr[1] = 0x00; pes_hdr[2] = 0x01; pes_hdr[3] = 0xE0;
        pes_hdr[4] = 0x00; pes_hdr[5] = 0x00; // unbounded video PES
        pes_hdr[6] = 0x80; pes_hdr[7] = 0x80; // PTS present
        pes_hdr[8] = 0x05;
        pes_hdr[9]  = static_cast<uint8_t>(0x21 | (((pts90 >> 30) & 0x07) << 1));
        pes_hdr[10] = static_cast<uint8_t>((pts90 >> 22) & 0xFF);
        pes_hdr[11] = static_cast<uint8_t>(0x01 | (((pts90 >> 15) & 0x7F) << 1));
        pes_hdr[12] = static_cast<uint8_t>((pts90 >> 7) & 0xFF);
        pes_hdr[13] = static_cast<uint8_t>(0x01 | ((pts90 & 0x7F) << 1));

        std::vector<uint8_t> pes;
        pes.reserve(14 + len);
        pes.insert(pes.end(), pes_hdr, pes_hdr + 14);
        pes.insert(pes.end(), data, data + len);

        size_t off = 0;
        bool first = true;
        while (off < pes.size()) {
            uint8_t pkt[188];
            std::memset(pkt, 0xFF, sizeof(pkt));
            pkt[0] = 0x47;
            pkt[1] = static_cast<uint8_t>((first ? 0x40 : 0x00) | 0x01);
            pkt[2] = 0x00;
            size_t rem = pes.size() - off;
            size_t payload_cap = 184;
            bool need_pcr = first;
            if (need_pcr) {
                size_t pcr_adapt = 8; // 1 len + 1 flags + 6 PCR
                size_t max_pay = 184 - pcr_adapt;
                size_t take = (rem < max_pay) ? rem : max_pay;
                size_t pad = max_pay - take;
                pkt[3] = static_cast<uint8_t>(0x30 | (cc_vid_++ & 0x0F));
                pkt[4] = static_cast<uint8_t>(7 + pad);
                pkt[5] = 0x10 | (keyframe ? 0x40 : 0x00); // PCR flag (+ random access)
                uint64_t pcr_base = pts90;
                pkt[6] = static_cast<uint8_t>(pcr_base >> 25);
                pkt[7] = static_cast<uint8_t>(pcr_base >> 17);
                pkt[8] = static_cast<uint8_t>(pcr_base >> 9);
                pkt[9] = static_cast<uint8_t>(pcr_base >> 1);
                pkt[10] = static_cast<uint8_t>(((pcr_base & 1) << 7) | 0x7E);
                pkt[11] = 0x00;
                std::memcpy(pkt + 188 - take, pes.data() + off, take);
                off += take;
            } else if (rem < payload_cap) {
                size_t adapt = payload_cap - rem;
                pkt[3] = static_cast<uint8_t>(0x30 | (cc_vid_++ & 0x0F));
                pkt[4] = static_cast<uint8_t>(adapt - 1);
                if (adapt >= 2) pkt[5] = 0x00;
                std::memcpy(pkt + 188 - rem, pes.data() + off, rem);
                off += rem;
            } else {
                pkt[3] = static_cast<uint8_t>(0x10 | (cc_vid_++ & 0x0F));
                std::memcpy(pkt + 4, pes.data() + off, payload_cap);
                off += payload_cap;
            }
            first = false;
            std::fwrite(pkt, 1, 188, fp_);
        }
    }

private:
    FILE* fp_;
    uint8_t cc_pat_ = 0;
    uint8_t cc_pmt_ = 0;
    uint8_t cc_vid_ = 0;
    uint64_t au_count_ = 0;
};

std::string make_filename(const char* dir, const char* prefix, const char* ext) {
    mkdir(dir, 0755);
    std::time_t t = std::time(nullptr);
    std::tm tm_val{};
    localtime_r(&t, &tm_val);
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s/%s_%04d%02d%02d_%02d%02d%02d.%s",
                  dir, prefix,
                  tm_val.tm_year + 1900, tm_val.tm_mon + 1, tm_val.tm_mday,
                  tm_val.tm_hour, tm_val.tm_min, tm_val.tm_sec, ext);
    return std::string(buf);
}

} // namespace

NativeRecorder::~NativeRecorder() {
    stop_recording();
}

bool NativeRecorder::capture_photo(MiApi& mi, uint16_t w, uint16_t h,
                                   const char* out_dir, std::string* out_path) {
    if (recording_.load()) {
        std::printf("[REC] Photo skipped while recording on shared SCL port 0\n");
        return false;
    }
    if (!mi.venc_create_chn || !mi.venc_start_recv || !mi.venc_get_stream ||
        !mi.venc_release_stream || !mi.venc_stop_recv || !mi.venc_destroy_chn || !mi.sys_bind2) {
        return false;
    }

    if (mi.venc_create_dev) {
        MI_VENC_InitParam_t init_p{w, h};
        mi.venc_create_dev(MI_VENC_DEV_JPEG, &init_p);
    }

    MI_VENC_ChnAttr_t attr{};
    attr.stVeAttr.eType = E_MI_VENC_MODTYPE_JPEGE;
    attr.stVeAttr.stAttrJpeg.u32MaxPicWidth = w;
    attr.stVeAttr.stAttrJpeg.u32MaxPicHeight = static_cast<uint32_t>((h + 15) & ~15);
    attr.stVeAttr.stAttrJpeg.u32BufSize = 4u * 1024u * 1024u;
    attr.stVeAttr.stAttrJpeg.bByFrame = 1;
    attr.stVeAttr.stAttrJpeg.u32PicWidth = w;
    attr.stVeAttr.stAttrJpeg.u32PicHeight = h;

    attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_MJPEGFIXQP;
    attr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum = 30;
    attr.stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen = 1;
    attr.stRcAttr.stAttrMjpegFixQp.u32Qfactor = 90;

    if (mi.venc_create_chn(MI_VENC_DEV_JPEG, 0, &attr) != 0) return false;

    if (mi.venc_set_input_cfg) {
        MI_VENC_InputSourceConfig_t src{E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE};
        mi.venc_set_input_cfg(MI_VENC_DEV_JPEG, 0, &src);
    }

    MI_SYS_ChnPort_t scl_p0{E_MI_MODULE_ID_SCL, 0, 0, 0};
    MI_SYS_ChnPort_t venc_in{E_MI_MODULE_ID_VENC, MI_VENC_DEV_JPEG, 0, 0};
    bool ok = false;
    if (mi.sys_bind2(0, &scl_p0, &venc_in, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0) == 0) {
        if (mi.venc_start_recv(MI_VENC_DEV_JPEG, 0) == 0) {
            for (int tries = 0; tries < 50; ++tries) {
                MI_VENC_ChnStat_t stat{};
                if (mi.venc_query && mi.venc_query(MI_VENC_DEV_JPEG, 0, &stat) == 0 && stat.u32CurPacks > 0) {
                    std::vector<MI_VENC_Pack_t> packs(stat.u32CurPacks);
                    MI_VENC_Stream_t stream{};
                    stream.pstPack = packs.data();
                    stream.u32PackCount = stat.u32CurPacks;
                    if (mi.venc_get_stream(MI_VENC_DEV_JPEG, 0, &stream, 200) == 0) {
                        std::string fname = make_filename(out_dir, "IMG", "jpg");
                        FILE* fp = std::fopen(fname.c_str(), "wb");
                        if (fp) {
                            for (uint32_t i = 0; i < stream.u32PackCount; ++i) {
                                if (packs[i].pu8Addr && packs[i].u32Len > 0) {
                                    std::fwrite(packs[i].pu8Addr, 1, packs[i].u32Len, fp);
                                }
                            }
                            std::fclose(fp);
                            if (out_path) *out_path = fname;
                            ok = true;
                        }
                        mi.venc_release_stream(MI_VENC_DEV_JPEG, 0, &stream);
                        break;
                    }
                }
                usleep(20000);
            }
            mi.venc_stop_recv(MI_VENC_DEV_JPEG, 0);
        }
        if (mi.sys_unbind) mi.sys_unbind(0, &scl_p0, &venc_in);
    }
    mi.venc_destroy_chn(MI_VENC_DEV_JPEG, 0);
    return ok;
}

bool NativeRecorder::start_recording(MiApi& mi, uint16_t w, uint16_t h,
                                     uint32_t bitrate, const char* out_dir, std::string* out_path) {
    if (recording_.load()) return false;
    if (!mi.venc_create_chn || !mi.venc_start_recv || !mi.venc_get_stream ||
        !mi.venc_release_stream || !mi.venc_stop_recv || !mi.venc_destroy_chn || !mi.sys_bind2) {
        return false;
    }

    mi_ = &mi;
    if (mi.venc_create_dev) {
        MI_VENC_InitParam_t init_p{w, h};
        mi.venc_create_dev(MI_VENC_DEV_H26X, &init_p);
    }

    MI_VENC_ChnAttr_t attr{};
    attr.stVeAttr.eType = E_MI_VENC_MODTYPE_H264E;
    attr.stVeAttr.stAttrH264e.u32MaxPicWidth = w;
    attr.stVeAttr.stAttrH264e.u32MaxPicHeight = h;
    attr.stVeAttr.stAttrH264e.u32Profile = 1;
    attr.stVeAttr.stAttrH264e.bByFrame = 1;
    attr.stVeAttr.stAttrH264e.u32PicWidth = w;
    attr.stVeAttr.stAttrH264e.u32PicHeight = h;

    attr.stRcAttr.eRcMode = E_MI_VENC_RC_MODE_H264CBR;
    attr.stRcAttr.stAttrH264Cbr.u32Gop = 30;
    attr.stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum = 30;
    attr.stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen = 1;
    attr.stRcAttr.stAttrH264Cbr.u32BitRate = bitrate;

    if (mi.venc_create_chn(MI_VENC_DEV_H26X, 0, &attr) != 0) return false;
    if (mi.venc_set_input_cfg) {
        MI_VENC_InputSourceConfig_t src{E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE};
        mi.venc_set_input_cfg(MI_VENC_DEV_H26X, 0, &src);
    }

    MI_SYS_ChnPort_t scl_p0{E_MI_MODULE_ID_SCL, 0, 0, 0};
    MI_SYS_ChnPort_t venc_in{E_MI_MODULE_ID_VENC, MI_VENC_DEV_H26X, 0, 0};
    if (mi.sys_bind2(0, &scl_p0, &venc_in, 30, 30, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0) != 0) {
        mi.venc_destroy_chn(MI_VENC_DEV_H26X, 0);
        return false;
    }
    if (mi.venc_start_recv(MI_VENC_DEV_H26X, 0) != 0) {
        if (mi.sys_unbind) mi.sys_unbind(0, &scl_p0, &venc_in);
        mi.venc_destroy_chn(MI_VENC_DEV_H26X, 0);
        return false;
    }

    std::string fname = make_filename(out_dir, "VID", "ts");
    ts_file_ = std::fopen(fname.c_str(), "wb");
    if (!ts_file_) {
        mi.venc_stop_recv(MI_VENC_DEV_H26X, 0);
        if (mi.sys_unbind) mi.sys_unbind(0, &scl_p0, &venc_in);
        mi.venc_destroy_chn(MI_VENC_DEV_H26X, 0);
        return false;
    }
    if (out_path) *out_path = fname;

    frames_.store(0);
    stop_req_.store(false);
    recording_.store(true);
    worker_ = std::thread(&NativeRecorder::writer_loop, this);
    return true;
}

void NativeRecorder::writer_loop() {
    TsMuxer mux(ts_file_);
    std::vector<uint8_t> au_buf;
    if (mi_->venc_request_idr) mi_->venc_request_idr(MI_VENC_DEV_H26X, 0, 1);

    while (!stop_req_.load()) {
        MI_VENC_ChnStat_t stat{};
        if (mi_->venc_query && mi_->venc_query(MI_VENC_DEV_H26X, 0, &stat) == 0 && stat.u32CurPacks > 0) {
            std::vector<MI_VENC_Pack_t> packs(stat.u32CurPacks);
            MI_VENC_Stream_t stream{};
            stream.pstPack = packs.data();
            stream.u32PackCount = stat.u32CurPacks;
            if (mi_->venc_get_stream(MI_VENC_DEV_H26X, 0, &stream, 50) == 0) {
                au_buf.clear();
                uint64_t pts = stream.u32PackCount ? packs[0].u64PTS : 0;
                for (uint32_t i = 0; i < stream.u32PackCount; ++i) {
                    if (packs[i].pu8Addr && packs[i].u32Len > 0) {
                        au_buf.insert(au_buf.end(), packs[i].pu8Addr, packs[i].pu8Addr + packs[i].u32Len);
                    }
                }
                if (!au_buf.empty()) {
                    bool key = (frames_.load() % 30 == 0);
                    mux.write_video_au(au_buf.data(), au_buf.size(), pts, key);
                    frames_.fetch_add(1);
                }
                mi_->venc_release_stream(MI_VENC_DEV_H26X, 0, &stream);
            }
        } else {
            usleep(5000);
        }
    }
}

void NativeRecorder::stop_recording() {
    if (!recording_.load()) return;
    stop_req_.store(true);
    if (worker_.joinable()) worker_.join();
    recording_.store(false);

    if (ts_file_) {
        std::fflush(ts_file_);
        std::fclose(ts_file_);
        ts_file_ = nullptr;
    }

    if (mi_) {
        MI_SYS_ChnPort_t scl_p0{E_MI_MODULE_ID_SCL, 0, 0, 0};
        MI_SYS_ChnPort_t venc_in{E_MI_MODULE_ID_VENC, MI_VENC_DEV_H26X, 0, 0};
        if (mi_->venc_stop_recv) mi_->venc_stop_recv(MI_VENC_DEV_H26X, 0);
        if (mi_->sys_unbind) mi_->sys_unbind(0, &scl_p0, &venc_in);
        if (mi_->venc_destroy_chn) mi_->venc_destroy_chn(MI_VENC_DEV_H26X, 0);
    }
}
