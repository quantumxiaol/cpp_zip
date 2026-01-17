#include "BitStream.h"

BitWriter::BitWriter(std::ostream& out) : out_(out), buffer_(0), bit_count_(0) {}

void BitWriter::writeBit(bool bit) {
  buffer_ = static_cast<uint8_t>((buffer_ << 1) | (bit ? 1 : 0));
  bit_count_++;
  if (bit_count_ == 8) {
    out_.put(static_cast<char>(buffer_));
    buffer_ = 0;
    bit_count_ = 0;
  }
}

void BitWriter::writeBits(const std::string& bits) {
  for (char c : bits) {
    writeBit(c == '1');
  }
}

uint8_t BitWriter::flush() {
  if (bit_count_ == 0) {
    return 0;
  }
  uint8_t padding = static_cast<uint8_t>(8 - bit_count_);
  buffer_ = static_cast<uint8_t>(buffer_ << padding);
  out_.put(static_cast<char>(buffer_));
  buffer_ = 0;
  bit_count_ = 0;
  return padding;
}

BitReader::BitReader(std::istream& in) : in_(in), buffer_(0), bits_left_(0) {}

bool BitReader::readBit(bool& bit) {
  if (bits_left_ == 0) {
    char c = 0;
    if (!in_.get(c)) {
      return false;
    }
    buffer_ = static_cast<uint8_t>(c);
    bits_left_ = 8;
  }
  bit = (buffer_ & 0x80) != 0;
  buffer_ = static_cast<uint8_t>(buffer_ << 1);
  bits_left_--;
  return true;
}
