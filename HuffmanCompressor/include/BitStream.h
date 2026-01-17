#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <array>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

class BitWriter {
 public:
  explicit BitWriter(std::ostream& out);

  void writeBit(bool bit);
  void writeBits(const std::string& bits);
  void writeCode(uint32_t bits, uint8_t len);
  uint8_t flush();

 private:
  std::ostream& out_;
  uint8_t buffer_;
  uint8_t bit_count_;
};

class BitReader {
 public:
  explicit BitReader(std::istream& in);

  bool readBit(bool& bit);

 private:
  bool fillBuffer();

  std::istream& in_;
  uint8_t buffer_;
  uint8_t bits_left_;
  static constexpr size_t kBufferSize = 64 * 1024;
  std::array<uint8_t, kBufferSize> byte_buffer_;
  size_t byte_pos_;
  size_t byte_count_;
};

#endif
