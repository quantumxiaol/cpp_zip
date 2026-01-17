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

  bool ensureBits(int count);
  uint8_t peek8Bits() const;
  void consume(int count);
  bool readBit(bool& bit);

 private:
  bool fillBuffer();

  std::istream& in_;
  uint64_t buffer_;
  int bits_count_;
  static constexpr size_t kBufferSize = 64 * 1024;
  std::array<uint8_t, kBufferSize> chunk_buffer_;
  size_t chunk_pos_;
  size_t chunk_size_;
};

#endif
