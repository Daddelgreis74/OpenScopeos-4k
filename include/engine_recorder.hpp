#pragma once

#include "mi_loader.hpp"

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

class NativeRecorder {
public:
    ~NativeRecorder();

    bool capture_photo(MiApi& mi, uint16_t w, uint16_t h,
                       const char* out_dir = "/mnt/mmc/DCIM",
                       std::string* out_path = nullptr);

    bool start_recording(MiApi& mi, uint16_t w, uint16_t h,
                         uint32_t bitrate = 20000000,
                         const char* out_dir = "/mnt/mmc/DCIM",
                         std::string* out_path = nullptr);

    void stop_recording();

    bool is_recording() const { return recording_.load(); }
    uint64_t frames_recorded() const { return frames_.load(); }

private:
    void writer_loop();

    MiApi* mi_ = nullptr;
    std::atomic<bool> recording_{false};
    std::atomic<bool> stop_req_{false};
    std::atomic<uint64_t> frames_{0};
    std::thread worker_;
    FILE* ts_file_ = nullptr;
};
