#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

static inline uint8_t clamp_u8(int v) {
    return static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
}

static void clean_dir(const char* dir) {
    DIR* d = opendir(dir);
    if (!d) return;
    struct dirent* ent;
    while ((ent = readdir(d)) != nullptr) {
        if (ent->d_name[0] == '.') continue;
        std::string p = std::string(dir) + "/" + ent->d_name;
        unlink(p.c_str());
    }
    closedir(d);
}

static std::string find_yuv(const char* dir) {
    DIR* d = opendir(dir);
    if (!d) return "";
    struct dirent* ent;
    std::string found;
    while ((ent = readdir(d)) != nullptr) {
        std::string name = ent->d_name;
        if (name.size() > 4 && name.substr(name.size() - 4) == ".yuv") {
            found = std::string(dir) + "/" + name;
            break;
        }
    }
    closedir(d);
    return found;
}

int main() {
    const char* snap_dir = "/tmp/snap";
    mkdir(snap_dir, 0755);
    clean_dir(snap_dir);

    int pfd = open("/proc/mi_modules/mi_scl/mi_scl0", O_WRONLY);
    if (pfd < 0) {
        std::printf("HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\n\r\nmi_scl0 open failed\n");
        return 1;
    }
    const char* cmd = "dumptaskfile 0 1 /tmp/snap/ 0 1\n";
    ssize_t wr = write(pfd, cmd, std::strlen(cmd));
    close(pfd);
    if (wr <= 0) {
        std::printf("HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\n\r\nmi_scl0 write failed\n");
        return 1;
    }

    // Poll up to 800ms for 1920x1080 NV12 frame (3110400 bytes)
    const size_t expected_size = 1920 * 1080 * 3 / 2;
    std::string yuv_path;
    for (int i = 0; i < 80; ++i) {
        if (yuv_path.empty()) yuv_path = find_yuv(snap_dir);
        if (!yuv_path.empty()) {
            struct stat st{};
            if (stat(yuv_path.c_str(), &st) == 0 && static_cast<size_t>(st.st_size) >= expected_size) {
                break;
            }
        }
        usleep(10000);
    }

    if (yuv_path.empty()) {
        std::printf("HTTP/1.0 503 Service Unavailable\r\nContent-Type: text/plain\r\n\r\nNo frame\n");
        return 1;
    }

    FILE* f = std::fopen(yuv_path.c_str(), "rb");
    if (!f) {
        std::printf("HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\n\r\nfopen failed\n");
        return 1;
    }
    std::vector<uint8_t> nv12(expected_size);
    size_t rd = std::fread(nv12.data(), 1, expected_size, f);
    std::fclose(f);
    unlink(yuv_path.c_str());

    if (rd < expected_size) {
        std::printf("HTTP/1.0 503 Service Unavailable\r\nContent-Type: text/plain\r\n\r\nIncomplete frame\n");
        return 1;
    }

    // Subsample 1920x1080 NV12 -> 640x360 24-bit BGR BMP (bottom-up)
    const int src_w = 1920;
    const int dst_w = 640;
    const int dst_h = 360;
    const uint32_t img_bytes = dst_w * dst_h * 3;
    const uint32_t file_bytes = 54 + img_bytes;

    uint8_t hdr[54] = {
        'B', 'M',
        static_cast<uint8_t>(file_bytes), static_cast<uint8_t>(file_bytes >> 8),
        static_cast<uint8_t>(file_bytes >> 16), static_cast<uint8_t>(file_bytes >> 24),
        0, 0, 0, 0,
        54, 0, 0, 0,
        40, 0, 0, 0,
        static_cast<uint8_t>(dst_w), static_cast<uint8_t>(dst_w >> 8), 0, 0,
        static_cast<uint8_t>(dst_h), static_cast<uint8_t>(dst_h >> 8), 0, 0,
        1, 0, 24, 0,
        0, 0, 0, 0,
        static_cast<uint8_t>(img_bytes), static_cast<uint8_t>(img_bytes >> 8),
        static_cast<uint8_t>(img_bytes >> 16), static_cast<uint8_t>(img_bytes >> 24),
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    const uint8_t* y_plane = nv12.data();
    const uint8_t* uv_plane = nv12.data() + (1920 * 1080);

    std::vector<uint8_t> bgr(img_bytes);
    for (int y = 0; y < dst_h; ++y) {
        int sy = y * 3;
        int out_row = (dst_h - 1 - y) * dst_w * 3;
        const uint8_t* y_row = y_plane + sy * src_w;
        const uint8_t* uv_row = uv_plane + (sy / 2) * src_w;
        for (int x = 0; x < dst_w; ++x) {
            int sx = x * 3;
            int Y = static_cast<int>(y_row[sx]) - 16;
            int uv_idx = (sx & ~1);
            int U = static_cast<int>(uv_row[uv_idx]) - 128;
            int V = static_cast<int>(uv_row[uv_idx + 1]) - 128;
            int C = 298 * (Y < 0 ? 0 : Y);
            int r = (C + 409 * V + 128) >> 8;
            int g = (C - 100 * U - 208 * V + 128) >> 8;
            int b = (C + 516 * U + 128) >> 8;
            int idx = out_row + x * 3;
            bgr[idx + 0] = clamp_u8(b);
            bgr[idx + 1] = clamp_u8(g);
            bgr[idx + 2] = clamp_u8(r);
        }
    }

    std::printf("HTTP/1.0 200 OK\r\nContent-Type: image/bmp\r\nCache-Control: no-store\r\n\r\n");
    std::fflush(stdout);
    std::fwrite(hdr, 1, sizeof(hdr), stdout);
    std::fwrite(bgr.data(), 1, bgr.size(), stdout);
    std::fflush(stdout);
    return 0;
}
