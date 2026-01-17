#ifndef BITSTREAM_H
#define BITSTREAM_H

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
  std::istream& in_;
  uint8_t buffer_;
  uint8_t bits_left_;
};

#endif
