#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>

class Huffman {
 public:
  static bool compressFile(const std::string& input_path,
                           const std::string& output_path);
  static bool decompressFile(const std::string& input_path,
                             const std::string& output_path);
};

#endif
