#include "wav.hpp"

#include <cstring>

#include "stubn/storage/file.hpp"

// WAV is little-endian, as are the DS and every desktop we build on.

namespace studio {

namespace {

constexpr std::uint32_t kDataStart = 512;

void put32(std::uint8_t* p, std::uint32_t v) {
    std::memcpy(p, &v, 4);
}
void put16(std::uint8_t* p, std::uint16_t v) {
    std::memcpy(p, &v, 2);
}
std::uint32_t get32(const std::uint8_t* p) {
    std::uint32_t v;
    std::memcpy(&v, p, 4);
    return v;
}
std::uint16_t get16(const std::uint8_t* p) {
    std::uint16_t v;
    std::memcpy(&v, p, 2);
    return v;
}

}  // namespace

bool WavWriter::writeHeader() {
    std::uint8_t h[kDataStart] = {};
    const std::uint32_t bytes = length_ * 2;
    std::memcpy(h, "RIFF", 4);
    put32(h + 4, kDataStart - 8 + bytes);
    std::memcpy(h + 8, "WAVEfmt ", 8);
    put32(h + 16, 16);
    put16(h + 20, 1);  // PCM
    put16(h + 22, 1);  // Mono
    put32(h + 24, rate_);
    put32(h + 28, rate_ * 2);
    put16(h + 32, 2);
    put16(h + 34, 16);
    std::memcpy(h + 36, "JUNK", 4);  // Padding up to the sector boundary
    put32(h + 40, kDataStart - 8 - 44);
    std::memcpy(h + kDataStart - 8, "data", 4);
    put32(h + kDataStart - 4, bytes);
    return std::fwrite(h, 1, sizeof(h), file_) == sizeof(h);
}

bool WavWriter::open(const std::string& path, std::uint32_t rate) {
    close();
    // Creates the folder as well.
    if (!stubn::storage::writeFile(path, {})) return false;
    file_ = std::fopen(path.c_str(), "wb");
    if (!file_) return false;
    rate_ = rate;
    length_ = 0;
    ok_ = writeHeader();
    return ok_;
}

bool WavWriter::append(const std::int16_t* samples, std::uint32_t count) {
    if (!file_) return false;
    const std::size_t n = std::fwrite(samples, 2, count, file_);
    length_ += static_cast<std::uint32_t>(n);
    ok_ = ok_ && n == count;
    return ok_;
}

bool WavWriter::close() {
    if (!file_) return false;
    ok_ = std::fseek(file_, 0, SEEK_SET) == 0 && writeHeader() && ok_;
    ok_ = std::fclose(file_) == 0 && ok_;
    file_ = nullptr;
    return ok_;
}

bool WavReader::open(const std::string& path) {
    close();
    file_ = std::fopen(path.c_str(), "rb");
    if (!file_) return false;
    std::uint8_t h[16];
    bool format = false;
    std::fseek(file_, 0, SEEK_END);
    const long size = std::ftell(file_);
    std::fseek(file_, 0, SEEK_SET);
    if (std::fread(h, 1, 12, file_) == 12 && std::memcmp(h, "RIFF", 4) == 0 &&
        std::memcmp(h + 8, "WAVE", 4) == 0) {
        while (std::fread(h, 1, 8, file_) == 8) {
            const std::uint32_t bytes = get32(h + 4);
            const long start = std::ftell(file_);
            const long left = size - start;
            if (std::memcmp(h, "data", 4) == 0) {
                if (!format) break;
                dataOffset_ = start;
                const auto present = static_cast<std::uint32_t>(left);
                length_ = (bytes < present ? bytes : present) / 2;
                return true;
            }
            if (std::memcmp(h, "fmt ", 4) == 0) {
                if (bytes < 16 || std::fread(h, 1, 16, file_) != 16) break;
                format = get16(h) == 1 && get16(h + 2) == 1 && get16(h + 14) == 16;
                rate_ = get32(h + 4);
            }
            if (left < 0 || bytes > static_cast<std::uint32_t>(left)) break;
            if (std::fseek(file_, start + static_cast<long>(bytes + (bytes & 1)), SEEK_SET) != 0)
                break;
        }
    }
    close();
    return false;
}

void WavReader::close() {
    if (file_) std::fclose(file_);
    file_ = nullptr;
    length_ = 0;
}

bool WavReader::seek(std::uint32_t sample) {
    return file_ && std::fseek(file_, dataOffset_ + static_cast<long>(sample) * 2, SEEK_SET) == 0;
}

std::uint32_t WavReader::read(std::int16_t* out, std::uint32_t count) {
    return file_ ? static_cast<std::uint32_t>(std::fread(out, 2, count, file_)) : 0;
}

}  // namespace studio
