#pragma once
#include <istream>
#include <vector>
#include <cstdint>

class BitReader {
public:
    explicit BitReader(std::istream& in, size_t bufferSize = 64 * 1024);

    // Disable copy
    BitReader(const BitReader&) = delete;
    BitReader& operator=(const BitReader&) = delete;

    bool readBit(bool& bit);
    bool readBits(uint64_t& value, size_t numBits);

private:
    bool fillBuffer();

    std::istream& in_;
    std::vector<uint8_t> buffer_;
    size_t bufferIndex_ = 0;
    size_t bytesInBuffer_ = 0;
    bool eofReached_ = false;

    uint8_t currentByte_ = 0;
    int bitCount_ = 0;
};
