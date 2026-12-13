#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>
#include <string>

static volatile sig_atomic_t g_running = 1;
static void on_signal(int) { g_running = 0; }

// Minimal 5x7 ASCII + German umlaut bitmap font (each column is 7 bits)
struct Glyph { uint32_t cp; uint8_t col[5]; };
static const Glyph kFont[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}}, {'!', {0x00,0x00,0x5F,0x00,0x00}},
    {':', {0x00,0x36,0x36,0x00,0x00}}, {'-', {0x08,0x08,0x08,0x08,0x08}},
    {'.', {0x00,0x60,0x60,0x00,0x00}}, {',', {0x00,0x50,0x30,0x00,0x00}},
    {'/', {0x20,0x10,0x08,0x04,0x02}}, {'(', {0x00,0x1C,0x22,0x41,0x00}},
    {')', {0x00,0x41,0x22,0x1C,0x00}}, {'=', {0x14,0x14,0x14,0x14,0x14}},
    {'_', {0x40,0x40,0x40,0x40,0x40}}, {'[', {0x00,0x7F,0x41,0x41,0x00}},
    {']', {0x00,0x41,0x41,0x7F,0x00}}, {'+', {0x08,0x08,0x3E,0x08,0x08}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}}, {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}}, {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}}, {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}}, {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}}, {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}}, {'B', {0x7F,0x49,0x49,0x49,0x36}},
    {'C', {0x3E,0x41,0x41,0x41,0x22}}, {'D', {0x7F,0x41,0x41,0x22,0x1C}},
    {'E', {0x7F,0x49,0x49,0x49,0x41}}, {'F', {0x7F,0x09,0x09,0x09,0x01}},
    {'G', {0x3E,0x41,0x49,0x49,0x7A}}, {'H', {0x7F,0x08,0x08,0x08,0x7F}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}}, {'J', {0x20,0x40,0x41,0x3F,0x01}},
    {'K', {0x7F,0x08,0x14,0x22,0x41}}, {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'M', {0x7F,0x02,0x0C,0x02,0x7F}}, {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'O', {0x3E,0x41,0x41,0x41,0x3E}}, {'P', {0x7F,0x09,0x09,0x09,0x06}},
    {'Q', {0x3E,0x41,0x51,0x21,0x5E}}, {'R', {0x7F,0x09,0x19,0x29,0x46}},
    {'S', {0x46,0x49,0x49,0x49,0x31}}, {'T', {0x01,0x01,0x7F,0x01,0x01}},
    {'U', {0x3F,0x40,0x40,0x40,0x3F}}, {'V', {0x1F,0x20,0x40,0x20,0x1F}},
    {'W', {0x3F,0x40,0x38,0x40,0x3F}}, {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'Y', {0x07,0x08,0x70,0x08,0x07}}, {'Z', {0x61,0x51,0x49,0x45,0x43}},
    {'a', {0x20,0x54,0x54,0x54,0x78}}, {'b', {0x7F,0x48,0x44,0x44,0x38}},
    {'c', {0x38,0x44,0x44,0x44,0x20}}, {'d', {0x38,0x44,0x44,0x48,0x7F}},
    {'e', {0x38,0x54,0x54,0x54,0x18}}, {'f', {0x08,0x7E,0x09,0x01,0x02}},
    {'g', {0x0C,0x52,0x52,0x52,0x3E}}, {'h', {0x7F,0x08,0x04,0x04,0x78}},
    {'i', {0x00,0x44,0x7D,0x40,0x00}}, {'j', {0x20,0x40,0x44,0x3D,0x00}},
    {'k', {0x7F,0x10,0x28,0x44,0x00}}, {'l', {0x00,0x41,0x7F,0x40,0x00}},
    {'m', {0x7C,0x04,0x18,0x04,0x78}}, {'n', {0x7C,0x08,0x04,0x04,0x78}},
    {'o', {0x38,0x44,0x44,0x44,0x38}}, {'p', {0x7C,0x14,0x14,0x14,0x08}},
    {'q', {0x08,0x14,0x14,0x18,0x7C}}, {'r', {0x7C,0x08,0x04,0x04,0x08}},
    {'s', {0x48,0x54,0x54,0x54,0x20}}, {'t', {0x04,0x3F,0x44,0x40,0x20}},
    {'u', {0x3C,0x40,0x40,0x20,0x7C}}, {'v', {0x1C,0x20,0x40,0x20,0x1C}},
    {'w', {0x3C,0x40,0x30,0x40,0x3C}}, {'x', {0x44,0x28,0x10,0x28,0x44}},
    {'y', {0x0C,0x50,0x50,0x50,0x3C}}, {'z', {0x44,0x64,0x54,0x4C,0x44}},
    {0x00E4, {0x20,0x55,0x54,0x55,0x78}}, // ä
    {0x00F6, {0x38,0x45,0x44,0x45,0x38}}, // ö
    {0x00FC, {0x3C,0x41,0x40,0x21,0x7C}}, // ü
    {0x00C4, {0x7C,0x13,0x12,0x13,0x7C}}, // Ä
    {0x00D6, {0x3C,0x43,0x42,0x43,0x3C}}, // Ö
    {0x00DC, {0x3E,0x41,0x40,0x41,0x3E}}, // Ü
    {0x00DF, {0x7E,0x09,0x49,0x36,0x00}}, // ß
};

static const uint8_t* find_glyph(uint32_t cp) {
    for (const auto& g : kFont) {
        if (g.cp == cp) return g.col;
    }
    return kFont[0].col;
}

class Framebuffer {
public:
    bool open_fb(const char* dev) {
        fd_ = open(dev, O_RDWR);
        if (fd_ < 0) return false;
        if (ioctl(fd_, FBIOGET_VSCREENINFO, &vinfo_) < 0 ||
            ioctl(fd_, FBIOGET_FSCREENINFO, &finfo_) < 0) {
            close(fd_);
            fd_ = -1;
            return false;
        }
        size_ = finfo_.smem_len;
        map_ = static_cast<uint8_t*>(mmap(nullptr, size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0));
        if (map_ == MAP_FAILED) {
            map_ = nullptr;
            close(fd_);
            fd_ = -1;
            return false;
        }
        return true;
    }

    ~Framebuffer() {
        if (map_) munmap(map_, size_);
        if (fd_ >= 0) close(fd_);
    }

    void fill_rect(int x, int y, int w, int h, uint32_t argb) {
        if (!map_ || vinfo_.bits_per_pixel != 32) return;
        for (int py = y; py < y + h; ++py) {
            if (py < 0 || py >= static_cast<int>(vinfo_.yres)) continue;
            uint32_t* row = reinterpret_cast<uint32_t*>(map_ + py * finfo_.line_length);
            for (int px = x; px < x + w; ++px) {
                if (px < 0 || px >= static_cast<int>(vinfo_.xres)) continue;
                row[px] = argb;
            }
        }
    }

    void draw_text(int x, int y, const char* utf8, int scale, uint32_t argb) {
        int cx = x;
        const uint8_t* p = reinterpret_cast<const uint8_t*>(utf8);
        while (*p) {
            uint32_t cp = *p++;
            if ((cp & 0xE0) == 0xC0 && (*p & 0xC0) == 0x80) {
                cp = ((cp & 0x1F) << 6) | (*p++ & 0x3F);
            }
            const uint8_t* col = find_glyph(cp);
            for (int i = 0; i < 5; ++i) {
                for (int j = 0; j < 7; ++j) {
                    if (col[i] & (1 << j)) {
                        fill_rect(cx + i * scale, y + j * scale, scale, scale, argb);
                    }
                }
            }
            cx += 6 * scale;
        }
    }

    uint32_t width() const { return vinfo_.xres; }
    uint32_t height() const { return vinfo_.yres; }
    uint32_t bpp() const { return vinfo_.bits_per_pixel; }

private:
    int fd_ = -1;
    fb_var_screeninfo vinfo_{};
    fb_fix_screeninfo finfo_{};
    uint8_t* map_ = nullptr;
    size_t size_ = 0;
};

int main(int argc, char** argv) {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    int duration_sec = 15;
    if (argc > 1) duration_sec = std::atoi(argv[1]);

    std::printf("=== YIZHAN 4K Firmware Probe (Meilenstein 1) ===\n");

    // 1. Check SigmaStar MI libraries
    const char* libs[] = {"libmi_sys.so", "libmi_sensor.so", "libmi_isp.so", "libmi_disp.so", "libmi_venc.so"};
    int loaded_libs = 0;
    for (const char* lib : libs) {
        void* h = dlopen(lib, RTLD_LAZY);
        std::printf("  dlopen(%s): %s\n", lib, h ? "OK" : dlerror());
        if (h) { loaded_libs++; dlclose(h); }
    }

    // 2. Open framebuffer
    Framebuffer fb;
    bool fb_ok = fb.open_fb("/dev/fb0");
    if (fb_ok) {
        std::printf("  /dev/fb0: %ux%u @ %u bpp\n", fb.width(), fb.height(), fb.bpp());
        fb.fill_rect(40, 40, 900, 220, 0xD0101824);
        fb.fill_rect(40, 40, 900, 4, 0xFF00D4FF);
        fb.draw_text(64, 64, "YIZHAN 4K - Eigene C++ Firmware (M1)", 3, 0xFFFFFFFF);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "FB: %ux%u %ubpp | MI-Libs: %d/5 OK", fb.width(), fb.height(), fb.bpp(), loaded_libs);
        fb.draw_text(64, 108, buf, 3, 0xFF00D4FF);
        fb.draw_text(64, 152, "Drücke Tasten/IR (15s Test)...", 3, 0xFFA0E0A0);
    } else {
        std::printf("  /dev/fb0 open failed: %s\n", std::strerror(errno));
    }

    // 3. Scan /dev/input/event0..5
    std::vector<pollfd> pfds;
    std::vector<std::string> pnames;
    for (int i = 0; i < 6; ++i) {
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) {
            char name[128] = "unknown";
            ioctl(fd, EVIOCGNAME(sizeof(name)), name);
            std::printf("  Input %s: %s\n", path, name);
            pfds.push_back({fd, POLLIN, 0});
            pnames.emplace_back(path);
        }
    }

    std::printf("Listening for key events for %d seconds...\n", duration_sec);
    for (int tick = 0; tick < duration_sec * 10 && g_running; ++tick) {
        if (pfds.empty()) { usleep(100000); continue; }
        int rc = poll(pfds.data(), pfds.size(), 100);
        if (rc > 0) {
            for (size_t i = 0; i < pfds.size(); ++i) {
                if (pfds[i].revents & POLLIN) {
                    input_event ev{};
                    while (read(pfds[i].fd, &ev, sizeof(ev)) == sizeof(ev)) {
                        if (ev.type == EV_KEY) {
                            std::printf("  [%s] KEY code=%u value=%d\n", pnames[i].c_str(), ev.code, ev.value);
                            std::fflush(stdout);
                            if (fb_ok) {
                                fb.fill_rect(64, 196, 850, 44, 0xD0101824);
                                char kbuf[96];
                                std::snprintf(kbuf, sizeof(kbuf), "Taste: %s code=%u val=%d", pnames[i].c_str(), ev.code, ev.value);
                                fb.draw_text(64, 200, kbuf, 3, 0xFFFFD166);
                            }
                        }
                    }
                }
            }
        }
    }

    for (auto& p : pfds) close(p.fd);
    std::printf("Probe finished.\n");
    return 0;
}
