# HuffmanCompressor

一个简单的霍夫曼编码压缩/解压示例，实现了文件头携带频率表、位级读写与命令行接口。

## 算法说明

- 统计频率：按字节读取输入文件，统计 0-255 每个字节的出现次数。
- 构建霍夫曼树：使用最小堆（频率小优先）合并节点，生成唯一的编码树。
- 生成码表：从根递归遍历，左边记作 0，右边记作 1；单一字符时编码为 "0"。
- 写入文件头：依次写入 Magic("HF")、不同字符数 N、(字符, 频率) 表，以及 Padding 位数。
- 写入数据体：再次读取原文件，按码表写入位流；不足 1 字节时补 0 并记录 Padding。
- 解压：读取文件头重建霍夫曼树；按位遍历树，走到叶子输出字节；根据频率总数停止。

## 优化思路与结果

关键目标是减少 "每个位/每个字节" 的函数调用与分支开销，让热点路径尽可能在寄存器里完成：

- 码表改为 `bits + len`，避免 `std::string` 的频繁遍历与比较。
- 解压输出改为 64KB 缓冲批量写，减少 `put()` 调用次数。
- BitReader 增加 64KB 输入缓冲，减少底层 I/O 次数。
- 引入 8-bit 查表的混合解码：短码快速输出，长码回退逐位走树。
- 将 BitReader 重构为 64-bit 蓄水池，`peek/consume` 变成 O(1) 位移，避免 "peek 8 位 + advance N 位" 的循环开销。

注意：查表法必须配合 O(1) 的 `peek/consume` 才能加速。若 `peek8Bits()` 内部仍循环读取 8 次位，会导致 "快路径" 反而更慢。

下面是同一台机器上的多轮测试结果（`TestFiles/input.png`，约 83MB，`outpng.huff` 约 67MB，时间有一定波动）：

| 阶段 | 关键改动 | Compress (ms) | Decompress (ms) |
| --- | --- | --- | --- |
| 基线 | 字符串码表 + 逐位读写 | ~5375 | ~3449 |
| 阶段 1 | 位码表 + 输出缓冲 | ~1556-1687 | ~3340 |
| 阶段 2 | peek/advance | ~1633 | ~4034 |
| 阶段 3 | 64-bit 蓄水池 + 8-bit 查表 | ~1751 | ~2112 |

结论：压缩端主要受码表表示和写码路径影响；解压端真正的瓶颈是 "逐位读 + 指针追逐"，只有把 `peek/consume` 变成常数开销后，查表法才有明显收益。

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
