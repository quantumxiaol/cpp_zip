# HuffmanCompressor

一个简单的霍夫曼编码压缩/解压示例，实现了文件头携带频率表、位级读写与命令行接口。

## 算法说明

- 统计频率：按字节读取输入文件，统计 0-255 每个字节的出现次数。
- 构建霍夫曼树：使用最小堆（频率小优先）合并节点，生成唯一的编码树。
- 生成码表：从根递归遍历，左边记作 0，右边记作 1；单一字符时编码为 "0"。
- 写入文件头：依次写入 Magic("HF")、不同字符数 N、(字符, 频率) 表，以及 Padding 位数。
- 写入数据体：再次读取原文件，按码表写入位流；不足 1 字节时补 0 并记录 Padding。
- 解压：读取文件头重建霍夫曼树；按位遍历树，走到叶子输出字节；根据频率总数停止。

## 编译与运行

```bash
# 配置与编译
cmake -S HuffmanCompressor -B HuffmanCompressor/build
cmake --build HuffmanCompressor/build

# 压缩
./HuffmanCompressor/build/huffman -c ./TestFiles/input.txt ./TestFiles/output.huff

./HuffmanCompressor/build/huffman -c ./TestFiles/input.png ./TestFiles/outpng.huff

# 解压
./HuffmanCompressor/build/huffman -d ./TestFiles/output.huff ./TestFiles/output.txt

./HuffmanCompressor/build/huffman -d ./TestFiles/outpng.huff ./TestFiles/outpng.png

# 比较
cd ./TestFiles
diff input.txt output.txt
md5 input.txt output.txt
```

## 目录结构

```
HuffmanCompressor/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── Huffman.cpp
│   └── BitStream.cpp
├── include/
│   ├── Huffman.h
│   └── BitStream.h
├── tests/
└── build/
```
