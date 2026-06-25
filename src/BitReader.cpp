#include "BitReader.h"

BitReader::BitReader(std::istream& in, size_t bufferSize)
    : in_(in), buffer_(bufferSize), bufferIndex_(0), bytesInBuffer_(0), eofReached_(false), currentByte_(0), bitCount_(0) {}

bool BitReader::readBit(bool& bit) {
    if (bitCount_ == 0) {
        if (bufferIndex_ >= bytesInBuffer_) {
            if (!fillBuffer()) {
                return false;
            }
        }
        currentByte_ = buffer_[bufferIndex_++];
        bitCount_ = 8;
    }
    bit = (currentByte_ >> (bitCount_ - 1)) & 1;
    bitCount_--;
    return true;
}

bool BitReader::readBits(uint64_t& value, size_t numBits) {
    value = 0;
    for (size_t i = 0; i < numBits; ++i) {
        bool bit = false;
        if (!readBit(bit)) {
            return false;
        }
        value = (value << 1) | (bit ? 1 : 0);
    }
    return true;
}

bool BitReader::fillBuffer() {
    if (eofReached_) return false;
    in_.read(reinterpret_cast<char*>(buffer_.data()), buffer_.size());
    bytesInBuffer_ = in_.gcount();
    bufferIndex_ = 0;
    if (bytesInBuffer_ == 0) {
        eofReached_ = true;
        return false;
    }
    return true;
}
