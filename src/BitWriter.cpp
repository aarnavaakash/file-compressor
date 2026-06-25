#include "BitWriter.h"

BitWriter::BitWriter(std::ostream& out, size_t bufferSize) 
    : out_(out), buffer_(bufferSize), bufferIndex_(0), bitBuffer_(0), bitCount_(0) {}

BitWriter::~BitWriter() {
    flush();
}

void BitWriter::writeBit(bool bit) {
    bitBuffer_ = (bitBuffer_ << 1) | (bit ? 1 : 0);
    bitCount_++;
    if (bitCount_ >= 8) {
        bitCount_ -= 8;
        writeByte(static_cast<uint8_t>((bitBuffer_ >> bitCount_) & 0xFF));
    }
}

void BitWriter::writeBits(uint64_t value, size_t numBits) {
    if (numBits == 0) return;
    bitBuffer_ = (bitBuffer_ << numBits) | value;
    bitCount_ += numBits;
    while (bitCount_ >= 8) {
        bitCount_ -= 8;
        writeByte(static_cast<uint8_t>((bitBuffer_ >> bitCount_) & 0xFF));
    }
}

void BitWriter::writeByte(uint8_t byte) {
    buffer_[bufferIndex_++] = byte;
    if (bufferIndex_ == buffer_.size()) {
        out_.write(reinterpret_cast<const char*>(buffer_.data()), buffer_.size());
        bufferIndex_ = 0;
    }
}

void BitWriter::flush() {
    if (bitCount_ > 0) {
        uint8_t byte = static_cast<uint8_t>((bitBuffer_ << (8 - bitCount_)) & 0xFF);
        writeByte(byte);
        bitBuffer_ = 0;
        bitCount_ = 0;
    }
    if (bufferIndex_ > 0) {
        out_.write(reinterpret_cast<const char*>(buffer_.data()), bufferIndex_);
        bufferIndex_ = 0;
    }
    out_.flush();
}
