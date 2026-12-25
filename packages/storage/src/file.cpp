#include "stubn/storage/file.hpp"

#include <sys/stat.h>

#include <cstdio>

namespace stubn::storage {

namespace {

void makeParents(const std::string& path) {
    for (std::size_t i = 1; i < path.size(); ++i) {
        if (path[i] == '/') mkdir(path.substr(0, i).c_str(), 0777);
    }
}

}  // namespace

std::vector<std::uint8_t> readFile(const std::string& path) {
    std::vector<std::uint8_t> data;
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return data;
    std::uint8_t buf[256];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0 && data.size() < 64 * 1024)
        data.insert(data.end(), buf, buf + n);
    std::fclose(f);
    return data;
}

bool writeFile(const std::string& path, std::span<const std::uint8_t> data) {
    makeParents(path);
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok =
        data.empty() || std::fwrite(data.data(), 1, data.size(), f) == data.size();
    return std::fclose(f) == 0 && ok;
}

std::uint16_t checksum16(std::span<const std::uint8_t> d) {
    std::uint16_t s = 0x5A5A;
    for (std::uint8_t b : d) s = static_cast<std::uint16_t>((s << 1 | s >> 15) ^ b);
    return s;
}

}  // namespace stubn::storage
