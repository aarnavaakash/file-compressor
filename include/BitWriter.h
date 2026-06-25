#pragma once
#include <ostream>
#include <vector>
#include <cstdint>

class BitWriter {
public:
    explicit BitWriter(std::ostream& out, size_t bufferSize = 64 * 1024);
    ~BitWriter();

    // Disable copy
    BitWriter(const BitWriter&) = delete;
    BitWriter& operator=(const BitWriter&) = delete;

    void writeBit(bool bit);
    void writeBits(uint64_t value, size_t numBits);
    void flush();

private:
    void writeByte(uint8_t byte);

    std::ostream& out_;
    std::vector<uint8_t> buffer_;
    size_t bufferIndex_ = 0;
    
    uint64_t bitBuffer_ = 0;
    int bitCount_ = 0;
};
