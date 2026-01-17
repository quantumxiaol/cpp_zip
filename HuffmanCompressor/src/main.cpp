#include "Huffman.h"

#include <chrono>
#include <iostream>
#include <string>

namespace {

void printUsage(const char* prog) {
  std::cerr << "Usage:\n"
            << "  " << prog << " -c <input> <output>\n"
            << "  " << prog << " -d <input> <output>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != 4) {
    printUsage(argv[0]);
    return 1;
  }

  std::string mode = argv[1];
  std::string input = argv[2];
  std::string output = argv[3];

  bool ok = false;
  auto start = std::chrono::steady_clock::now();
  if (mode == "-c" || mode == "--compress") {
    ok = Huffman::compressFile(input, output);
  } else if (mode == "-d" || mode == "--decompress") {
    ok = Huffman::decompressFile(input, output);
  } else {
    printUsage(argv[0]);
    return 1;
  }
  auto end = std::chrono::steady_clock::now();
  auto elapsed_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
  std::cout << (mode == "-c" || mode == "--compress" ? "Compress" : "Decompress")
            << " time: " << elapsed_ms << " ms\n";

  return ok ? 0 : 1;
}
