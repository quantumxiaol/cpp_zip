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

struct Code {
  uint32_t bits;
  uint8_t len;
};

struct TableEntry {
  uint8_t ch = 0;
  uint8_t len = 0;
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

bool buildCodeTable(Node* node,
                    uint32_t bits,
                    uint8_t len,
                    std::array<Code, 256>& codes) {
  constexpr uint8_t kMaxCodeBits = 32;
  if (!node) {
    return true;
  }

  if (node->isLeaf()) {
    if (len == 0) {
      codes[node->ch] = {0U, 1};
      return true;
    }
    if (len > kMaxCodeBits) {
      return false;
    }
    codes[node->ch] = {bits, len};
    return true;
  }

  if (len >= kMaxCodeBits) {
    return false;
  }

  if (!buildCodeTable(node->left, static_cast<uint32_t>(bits << 1),
                      static_cast<uint8_t>(len + 1), codes)) {
    return false;
  }
  return buildCodeTable(node->right,
                        static_cast<uint32_t>((bits << 1) | 1U),
                        static_cast<uint8_t>(len + 1), codes);
}

void buildLookupTable(Node* node,
                      uint32_t bits,
                      uint8_t depth,
                      std::array<TableEntry, 256>& table) {
  if (!node) {
    return;
  }

  if (node->isLeaf()) {
    if (depth == 0) {
      for (auto& entry : table) {
        entry.ch = node->ch;
        entry.len = 1;
      }
      return;
    }
    if (depth <= 8) {
      uint8_t shift = static_cast<uint8_t>(8 - depth);
      uint32_t start = bits << shift;
      uint32_t end = (bits + 1U) << shift;
      for (uint32_t i = start; i < end; ++i) {
        table[i].ch = node->ch;
        table[i].len = depth;
      }
    }
    return;
  }

  if (depth >= 8) {
    return;
  }

  buildLookupTable(node->left, static_cast<uint32_t>(bits << 1),
                   static_cast<uint8_t>(depth + 1), table);
  buildLookupTable(node->right,
                   static_cast<uint32_t>((bits << 1) | 1U),
                   static_cast<uint8_t>(depth + 1), table);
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

  std::array<Code, 256> codes{};
  if (!buildCodeTable(root, 0U, 0, codes)) {
    std::cerr << "Huffman code length exceeds 32 bits.\n";
    freeTree(root);
    return false;
  }

  uint64_t total_bits = 0;
  for (size_t i = 0; i < freq.size(); ++i) {
    if (freq[i] > 0) {
      total_bits += static_cast<uint64_t>(freq[i]) * codes[i].len;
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
      const Code& code = codes[static_cast<unsigned char>(buffer[i])];
      writer.writeCode(code.bits, code.len);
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
    constexpr size_t kOutBufferSize = 1 << 16;
    std::array<char, kOutBufferSize> out_buffer{};
    out_buffer.fill(static_cast<char>(root->ch));
    uint64_t remaining = total_symbols;
    while (remaining > 0) {
      size_t chunk = remaining > kOutBufferSize
                         ? kOutBufferSize
                         : static_cast<size_t>(remaining);
      out.write(out_buffer.data(), static_cast<std::streamsize>(chunk));
      remaining -= chunk;
    }
    freeTree(root);
    return out.good();
  }

  constexpr size_t kOutBufferSize = 1 << 16;
  std::array<char, kOutBufferSize> out_buffer{};
  size_t out_pos = 0;
  uint64_t written = 0;

  std::array<TableEntry, 256> table{};
  buildLookupTable(root, 0U, 0, table);

  BitReader reader(in);
  while (written < total_symbols) {
    if (reader.ensureBits(8)) {
      uint8_t peek_bits = reader.peek8Bits();
      const TableEntry& entry = table[peek_bits];
      if (entry.len != 0) {
        out_buffer[out_pos++] = static_cast<char>(entry.ch);
        if (out_pos == out_buffer.size()) {
          out.write(out_buffer.data(), static_cast<std::streamsize>(out_pos));
          out_pos = 0;
        }
        written++;
        reader.consume(entry.len);
        continue;
      }
    }

    Node* current = root;
    bool bit = false;
    while (true) {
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
        out_buffer[out_pos++] = static_cast<char>(current->ch);
        if (out_pos == out_buffer.size()) {
          out.write(out_buffer.data(), static_cast<std::streamsize>(out_pos));
          out_pos = 0;
        }
        written++;
        break;
      }
    }
  }

  if (out_pos > 0) {
    out.write(out_buffer.data(), static_cast<std::streamsize>(out_pos));
  }

  freeTree(root);
  return out.good();
}
