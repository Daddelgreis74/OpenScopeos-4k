#pragma once

#include "mi_loader.hpp"

#include <atomic>
#include <cstdint>
#include <thread>

class NativeUvcStreamer {
public:
    ~NativeUvcStreamer();

    bool start(MiApi& mi, uint16_t cap_w, uint16_t cap_h, const char* dev_path = "/dev/video0");
    void stop();

    bool is_streaming() const { return streaming_.load(); }
    uint16_t cur_width() const { return cur_w_.load(); }
    uint16_t cur_height() const { return cur_h_.load(); }

private:
    void loop();
    void start_stream();
    void stop_stream();
    void handle_events();
    void pump_frame();

    MiApi* mi_ = nullptr;
    int fd_ = -1;
    uint16_t cap_w_ = 3840;
    uint16_t cap_h_ = 2160;
    std::atomic<bool> running_{false};
    std::atomic<bool> stop_req_{false};
    std::atomic<bool> streaming_{false};
    std::atomic<uint16_t> cur_w_{1920};
    std::atomic<uint16_t> cur_h_{1080};
    std::thread worker_;

    struct V4l2Buf {
        void* addr = nullptr;
        uint32_t len = 0;
    };
    V4l2Buf bufs_[3]{};
    uint32_t buf_count_ = 0;
    bool venc_up_ = false;
    bool scl_up_ = false;
    uint8_t cur_cs_ = 0x01; // 1=PROBE, 2=COMMIT
};
