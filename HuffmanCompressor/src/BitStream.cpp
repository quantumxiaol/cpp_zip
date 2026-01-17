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

void BitWriter::writeCode(uint32_t bits, uint8_t len) {
  if (len == 0) {
    return;
  }
  uint8_t local_buffer = buffer_;
  uint8_t local_count = bit_count_;
  for (int i = static_cast<int>(len) - 1; i >= 0; --i) {
    bool bit = ((bits >> i) & 1U) != 0;
    local_buffer = static_cast<uint8_t>((local_buffer << 1) | (bit ? 1 : 0));
    local_count++;
    if (local_count == 8) {
      out_.put(static_cast<char>(local_buffer));
      local_buffer = 0;
      local_count = 0;
    }
  }
  buffer_ = local_buffer;
  bit_count_ = local_count;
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

BitReader::BitReader(std::istream& in)
    : in_(in),
      buffer_(0),
      bits_count_(0),
      chunk_buffer_{},
      chunk_pos_(0),
      chunk_size_(0) {}

bool BitReader::fillBuffer() {
  in_.read(reinterpret_cast<char*>(chunk_buffer_.data()),
           static_cast<std::streamsize>(chunk_buffer_.size()));
  chunk_size_ = static_cast<size_t>(in_.gcount());
  chunk_pos_ = 0;
  return chunk_size_ > 0;
}

bool BitReader::ensureBits(int count) {
  while (bits_count_ < count) {
    if (chunk_pos_ == chunk_size_) {
      if (!fillBuffer()) {
        break;
      }
    }
    uint8_t byte = chunk_buffer_[chunk_pos_++];
    buffer_ |= static_cast<uint64_t>(byte) << (56 - bits_count_);
    bits_count_ += 8;
  }
  return bits_count_ >= count;
}

uint8_t BitReader::peek8Bits() const {
  return static_cast<uint8_t>(buffer_ >> 56);
}

void BitReader::consume(int count) {
  buffer_ <<= count;
  bits_count_ -= count;
}

bool BitReader::readBit(bool& bit) {
  if (!ensureBits(1)) {
    return false;
  }
  bit = (buffer_ & 0x8000000000000000ULL) != 0;
  consume(1);
  return true;
}
