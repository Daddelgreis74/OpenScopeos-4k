#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <mtd/mtd-user.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

static bool ends_with(const char* s, const char* suffix) {
    size_t ls = std::strlen(s);
    size_t lsf = std::strlen(suffix);
    return ls >= lsf && std::strcmp(s + ls - lsf, suffix) == 0;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "Usage: %s <mtd_dev> <image_file> [--verify-only]\n", argv[0]);
        return 1;
    }

    const char* mtd_dev = argv[1];
    const char* img_path = argv[2];
    bool verify_only = (argc >= 4 && std::strcmp(argv[3], "--verify-only") == 0);

    FILE* f = std::fopen(img_path, "rb");
    if (!f) {
        std::fprintf(stderr, "Error opening image %s: %s\n", img_path, std::strerror(errno));
        return 1;
    }
    struct stat st{};
    if (fstat(fileno(f), &st) < 0 || st.st_size <= 1024) {
        std::fprintf(stderr, "Invalid image size (%ld bytes)\n", static_cast<long>(st.st_size));
        std::fclose(f);
        return 1;
    }
    size_t file_size = static_cast<size_t>(st.st_size);
    std::vector<uint8_t> data(file_size);
    if (std::fread(data.data(), 1, file_size, f) != file_size) {
        std::fprintf(stderr, "Error reading image %s\n", img_path);
        std::fclose(f);
        return 1;
    }
    std::fclose(f);

    if (ends_with(mtd_dev, "mtd2")) {
        if (file_size < 3 || data[0] != 0x1F || data[1] != 0x8B || data[2] != 0x08) {
            std::fprintf(stderr, "Error: %s is not a valid gzip stream (expected for mtd2 rootfs)\n", img_path);
            return 1;
        }
    }

    int fd = open(mtd_dev, verify_only ? O_RDONLY : O_RDWR);
    if (fd < 0) {
        std::fprintf(stderr, "Error opening %s: %s\n", mtd_dev, std::strerror(errno));
        return 1;
    }

    mtd_info_t info{};
    if (ioctl(fd, MEMGETINFO, &info) < 0) {
        std::fprintf(stderr, "MEMGETINFO failed on %s: %s\n", mtd_dev, std::strerror(errno));
        close(fd);
        return 1;
    }

    std::printf("MTD %s: size=%u bytes, erasesize=%u bytes | image=%zu bytes\n",
                mtd_dev, info.size, info.erasesize, file_size);

    if (file_size > info.size || info.erasesize == 0) {
        std::fprintf(stderr, "Error: image (%zu) exceeds MTD size (%u)\n", file_size, info.size);
        close(fd);
        return 1;
    }

    uint32_t erase_sz = info.erasesize;
    size_t blocks = (file_size + erase_sz - 1) / erase_sz;

    if (!verify_only) {
        std::vector<uint8_t> chunk(erase_sz, 0xFF);
        for (size_t b = 0; b < blocks; ++b) {
            erase_info_t ei{};
            ei.start = static_cast<uint32_t>(b * erase_sz);
            ei.length = erase_sz;
            if (ioctl(fd, MEMERASE, &ei) < 0) {
                std::fprintf(stderr, "MEMERASE failed at 0x%x: %s\n", ei.start, std::strerror(errno));
                close(fd);
                return 1;
            }
            size_t off = b * erase_sz;
            size_t rem = file_size - off;
            size_t copy_len = rem < erase_sz ? rem : erase_sz;
            std::fill(chunk.begin(), chunk.end(), 0xFF);
            std::memcpy(chunk.data(), data.data() + off, copy_len);

            if (lseek(fd, static_cast<off_t>(off), SEEK_SET) < 0 ||
                write(fd, chunk.data(), erase_sz) != static_cast<ssize_t>(erase_sz)) {
                std::fprintf(stderr, "Write failed at 0x%zx: %s\n", off, std::strerror(errno));
                close(fd);
                return 1;
            }
            if ((b % 16) == 0 || b + 1 == blocks) {
                std::printf("  Flashed %zu / %zu blocks (%zu%%)\n",
                            b + 1, blocks, ((b + 1) * 100) / blocks);
                std::fflush(stdout);
            }
        }
    }

    // Full byte-for-byte read-back verification
    std::printf("Verifying %zu bytes on %s...\n", file_size, mtd_dev);
    if (lseek(fd, 0, SEEK_SET) < 0) {
        std::fprintf(stderr, "lseek failed for verify\n");
        close(fd);
        return 1;
    }
    std::vector<uint8_t> rbuf(erase_sz);
    for (size_t off = 0; off < file_size; ) {
        size_t to_read = file_size - off;
        if (to_read > erase_sz) to_read = erase_sz;
        ssize_t n = read(fd, rbuf.data(), to_read);
        if (n <= 0) {
            std::fprintf(stderr, "Read-back failed at 0x%zx: %s\n", off, std::strerror(errno));
            close(fd);
            return 1;
        }
        if (std::memcmp(rbuf.data(), data.data() + off, static_cast<size_t>(n)) != 0) {
            std::fprintf(stderr, "VERIFY MISMATCH near offset 0x%zx!\n", off);
            close(fd);
            return 1;
        }
        off += static_cast<size_t>(n);
    }

    close(fd);
    std::printf("SUCCESS: %zu bytes verified 100%% on %s.\n", file_size, mtd_dev);
    return 0;
}
