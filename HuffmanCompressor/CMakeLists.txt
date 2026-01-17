cmake_minimum_required(VERSION 3.10)
project(HuffmanCompressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(huffman
  src/main.cpp
  src/Huffman.cpp
  src/BitStream.cpp
)

target_include_directories(huffman PRIVATE include)
