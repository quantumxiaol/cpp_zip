#include "Huffman.h"

#include "BitStream.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

namespace {

struct Node {
  unsigned char ch;
  uint32_t freq;
  unsigned char min_char;
  Node* left;
  Node* right;

  Node(unsigned char c, uint32_t f)
      : ch(c), freq(f), min_char(c), left(nullptr), right(nullptr) {}

  Node(Node* l, Node* r)
      : ch(0),
        freq(l->freq + r->freq),
        min_char(l->min_char < r->min_char ? l->min_char : r->min_char),
        left(l),
        right(r) {}

  bool isLeaf() const { return left == nullptr && right == nullptr; }
};

struct NodeCompare {
  bool operator()(const Node* a, const Node* b) const {
    if (a->freq != b->freq) {
      return a->freq > b->freq;
    }
    return a->min_char > b->min_char;
  }
};

void freeTree(Node* node) {
  if (!node) {
    return;
  }
  freeTree(node->left);
  freeTree(node->right);
  delete node;
}

uint16_t countDistinct(const std::array<uint32_t, 256>& freq) {
  uint16_t count = 0;
  for (uint32_t f : freq) {
    if (f > 0) {
      count++;
    }
  }
  return count;
}

uint64_t countTotalSymbols(const std::array<uint32_t, 256>& freq) {
  uint64_t total = 0;
  for (uint32_t f : freq) {
    total += f;
  }
  return total;
}

Node* buildTree(const std::array<uint32_t, 256>& freq) {
  std::priority_queue<Node*, std::vector<Node*>, NodeCompare> pq;
  for (size_t i = 0; i < freq.size(); ++i) {
    if (freq[i] > 0) {
      pq.push(new Node(static_cast<unsigned char>(i), freq[i]));
    }
  }

  if (pq.empty()) {
    return nullptr;
  }

  while (pq.size() > 1) {
    Node* left = pq.top();
    pq.pop();
    Node* right = pq.top();
    pq.pop();
    pq.push(new Node(left, right));
  }

  return pq.top();
}

void buildCodeTable(Node* node,
                    std::string& path,
                    std::array<std::string, 256>& codes) {
  if (!node) {
    return;
  }

  if (node->isLeaf()) {
    codes[node->ch] = path.empty() ? "0" : path;
    return;
  }

  path.push_back('0');
  buildCodeTable(node->left, path, codes);
  path.pop_back();

  path.push_back('1');
  buildCodeTable(node->right, path, codes);
  path.pop_back();
}

}  // namespace

bool Huffman::compressFile(const std::string& input_path,
                           const std::string& output_path) {
  std::ifstream in(input_path, std::ios::binary);
  if (!in) {
    std::cerr << "Failed to open input file: " << input_path << "\n";
    return false;
  }

  std::array<uint32_t, 256> freq{};
  char buffer[4096];
  while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0) {
    std::streamsize count = in.gcount();
    for (std::streamsize i = 0; i < count; ++i) {
      freq[static_cast<unsigned char>(buffer[i])]++;
    }
  }

  Node* root = buildTree(freq);
  uint16_t distinct = countDistinct(freq);

  std::ofstream out(output_path, std::ios::binary);
  if (!out) {
    std::cerr << "Failed to open output file: " << output_path << "\n";
    freeTree(root);
    return false;
  }

  const char magic[2] = {'H', 'F'};
  out.write(magic, sizeof(magic));
  out.write(reinterpret_cast<const char*>(&distinct), sizeof(distinct));

  for (size_t i = 0; i < freq.size(); ++i) {
    if (freq[i] == 0) {
      continue;
    }
    unsigned char ch = static_cast<unsigned char>(i);
    uint32_t f = freq[i];
    out.write(reinterpret_cast<const char*>(&ch), sizeof(ch));
    out.write(reinterpret_cast<const char*>(&f), sizeof(f));
  }

  if (distinct == 0) {
    uint8_t padding = 0;
    out.write(reinterpret_cast<const char*>(&padding), sizeof(padding));
    return out.good();
  }

  std::array<std::string, 256> codes{};
  std::string path;
  buildCodeTable(root, path, codes);

  uint64_t total_bits = 0;
  for (size_t i = 0; i < freq.size(); ++i) {
    if (freq[i] > 0) {
      total_bits += static_cast<uint64_t>(freq[i]) * codes[i].size();
    }
  }
  uint8_t padding = static_cast<uint8_t>((8 - (total_bits % 8)) % 8);
  out.write(reinterpret_cast<const char*>(&padding), sizeof(padding));

  in.clear();
  in.seekg(0, std::ios::beg);
  if (!in) {
    std::cerr << "Failed to rewind input file: " << input_path << "\n";
    freeTree(root);
    return false;
  }

  BitWriter writer(out);
  while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0) {
    std::streamsize count = in.gcount();
    for (std::streamsize i = 0; i < count; ++i) {
      const std::string& code = codes[static_cast<unsigned char>(buffer[i])];
      writer.writeBits(code);
    }
  }

  uint8_t actual_padding = writer.flush();
  if (actual_padding != padding) {
    std::cerr << "Padding mismatch while writing output.\n";
    freeTree(root);
    return false;
  }

  freeTree(root);
  return out.good();
}

bool Huffman::decompressFile(const std::string& input_path,
                             const std::string& output_path) {
  std::ifstream in(input_path, std::ios::binary);
  if (!in) {
    std::cerr << "Failed to open input file: " << input_path << "\n";
    return false;
  }

  char magic[2] = {};
  if (!in.read(magic, sizeof(magic)) || magic[0] != 'H' || magic[1] != 'F') {
    std::cerr << "Invalid or missing magic header.\n";
    return false;
  }

  uint16_t distinct = 0;
  if (!in.read(reinterpret_cast<char*>(&distinct), sizeof(distinct))) {
    std::cerr << "Failed to read distinct count.\n";
    return false;
  }
  if (distinct > 256) {
    std::cerr << "Distinct count out of range.\n";
    return false;
  }

  std::array<uint32_t, 256> freq{};
  for (uint16_t i = 0; i < distinct; ++i) {
    unsigned char ch = 0;
    uint32_t f = 0;
    if (!in.read(reinterpret_cast<char*>(&ch), sizeof(ch)) ||
        !in.read(reinterpret_cast<char*>(&f), sizeof(f))) {
      std::cerr << "Failed to read frequency table.\n";
      return false;
    }
    freq[ch] = f;
  }

  uint8_t padding = 0;
  if (!in.read(reinterpret_cast<char*>(&padding), sizeof(padding))) {
    std::cerr << "Failed to read padding info.\n";
    return false;
  }
  if (padding > 7) {
    std::cerr << "Invalid padding value.\n";
    return false;
  }

  Node* root = buildTree(freq);

  std::ofstream out(output_path, std::ios::binary);
  if (!out) {
    std::cerr << "Failed to open output file: " << output_path << "\n";
    freeTree(root);
    return false;
  }

  uint64_t total_symbols = countTotalSymbols(freq);
  if (total_symbols == 0 || !root) {
    freeTree(root);
    return out.good();
  }

  if (root->isLeaf()) {
    for (uint64_t i = 0; i < total_symbols; ++i) {
      out.put(static_cast<char>(root->ch));
    }
    freeTree(root);
    return out.good();
  }

  BitReader reader(in);
  Node* current = root;
  uint64_t written = 0;
  bool bit = false;
  while (written < total_symbols) {
    if (!reader.readBit(bit)) {
      std::cerr << "Unexpected end of compressed data.\n";
      freeTree(root);
      return false;
    }
    current = bit ? current->right : current->left;
    if (!current) {
      std::cerr << "Corrupted Huffman tree traversal.\n";
      freeTree(root);
      return false;
    }
    if (current->isLeaf()) {
      out.put(static_cast<char>(current->ch));
      written++;
      current = root;
    }
  }

  freeTree(root);
  return out.good();
}
