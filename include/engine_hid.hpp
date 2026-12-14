#pragma once

#include <atomic>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>

enum class HidEventType {
    MouseMove,
    MouseButton,
    MouseWheel,
    KeyDown
};

struct HidEvent {
    HidEventType type;
    int dx = 0;
    int dy = 0;
    int wheel = 0;
    uint8_t buttons = 0; // bit 0 = left, bit 1 = right, bit 2 = middle
    uint8_t key = 0;     // USB HID Usage ID (Boot Keyboard)
    uint8_t mods = 0;    // modifier bitmask
};

class UsbHidHost {
public:
    ~UsbHidHost() { stop(); }

    bool start();
    void stop();
    bool poll_event(HidEvent& out);

    bool has_mouse() const { return mouse_count_.load() > 0; }
    bool has_keyboard() const { return kbd_count_.load() > 0; }

private:
    void worker_loop();
    void push_event(const HidEvent& ev);

    std::atomic<bool> running_{false};
    std::atomic<int> mouse_count_{0};
    std::atomic<int> kbd_count_{0};
    std::thread thread_;
    std::mutex mtx_;
    std::deque<HidEvent> queue_;
};
