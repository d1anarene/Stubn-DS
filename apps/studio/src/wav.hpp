#pragma once

// 16-bit mono WAV files, streamed: a take is far bigger than the DS's memory.

#include <cstdint>
#include <cstdio>
#include <string>

namespace studio {

/// Writes a WAV file piece by piece. The audio starts at byte 512, so the
/// card sees whole sectors.
class WavWriter {
public:
    ~WavWriter() { close(); }

    bool open(const std::string& path, std::uint32_t rate);
    bool append(const std::int16_t* samples, std::uint32_t count);
    /// Completes the header. False if anything went wrong since open().
    bool close();
    bool isOpen() const { return file_ != nullptr; }
    std::uint32_t length() const { return length_; }

private:
    bool writeHeader();

    std::FILE* file_ = nullptr;
    std::uint32_t rate_ = 0;
    std::uint32_t length_ = 0;
    bool ok_ = true;
};

class WavReader {
public:
    ~WavReader() { close(); }

    /// Accepts 16-bit mono PCM only.
    bool open(const std::string& path);
    void close();
    bool isOpen() const { return file_ != nullptr; }
    std::uint32_t length() const { return length_; }
    std::uint32_t rate() const { return rate_; }
    bool seek(std::uint32_t sample);
    std::uint32_t read(std::int16_t* out, std::uint32_t count);

private:
    std::FILE* file_ = nullptr;
    long dataOffset_ = 0;
    std::uint32_t length_ = 0;
    std::uint32_t rate_ = 0;
};

}  // namespace studio
