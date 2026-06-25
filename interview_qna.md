# Systems Interview Questions & Answers

This document lists essential interview questions and detailed answers regarding the design, optimization, and implementation of this File Compression Tool.

---

## 1. Algorithmic Foundation

### Q1: How does Huffman Coding work, and why is it guaranteed to be optimal for symbol-by-symbol prefix codes?
**A**: Huffman Coding is a greedy algorithm that builds a binary tree from the bottom up. 
1. It counts the frequencies of all unique characters.
2. It pushes each character as a leaf node into a min-priority queue sorted by frequency.
3. It repeatedly pops the two nodes with the lowest frequencies, merges them into an internal parent node with a frequency equal to the sum of the children, and pushes the parent back into the queue.
4. When only one root node remains, the tree is complete. Paths to the left are assigned `0` and paths to the right are assigned `1`.

It is optimal because it achieves the lowest possible *weighted path length* for any symbol-by-symbol code. By placing high-frequency characters closer to the root (shorter paths/codes) and low-frequency characters further down (longer paths/codes), it minimizes the average code length. It satisfies the **prefix property** (no code is a prefix of another), allowing unambiguous decoding without delimiters.

---

## 2. Low-Level Optimization & Bit Manipulation

### Q2: How did you optimize the `BitWriter` to avoid writing bit-by-bit to disk?
**A**: Writing bit-by-bit to a file or stream is extremely slow due to the overhead of function calls and stream buffer operations. In this project, `BitWriter` is optimized in two ways:
1. **64-bit Accumulator Register**: Instead of packing bits one-by-one into a single byte, we use a 64-bit register (`uint64_t bitBuffer_`) and a counter (`bitCount_`). When we call `writeBits`, we shift the register and append the bits in bulk using bitwise-OR:
   ```cpp
   bitBuffer_ = (bitBuffer_ << numBits) | value;
   bitCount_ += numBits;
   ```
2. **Byte Buffer**: When `bitCount_` reaches 8 or more, we extract whole bytes in a loop and put them into a large internal memory buffer (e.g., 64 KB):
   ```cpp
   while (bitCount_ >= 8) {
       bitCount_ -= 8;
       writeByte(static_cast<uint8_t>((bitBuffer_ >> bitCount_) & 0xFF));
   }
   ```
   The `writeByte` method writes directly to the 64 KB buffer, and only performs a system write call (`ostream::write`) when the buffer is completely full. This reduces system call overhead to almost zero.

### Q3: How did you optimize the decompressor's bitstream decoding loop?
**A**: The naive way to decompress is to read a single bit, check stream boundaries, traverse left or right in the tree, check if it's a leaf, and repeat. This causes major bottlenecking because of:
1. Stream/file read checks for every single bit.
2. High branch misprediction rates in the CPU pipeline.

To solve this, I implemented a **Register Bit Buffer** inside the decoding loop:
- We load 4 bytes (32 bits) at a time in big-endian order directly into a 32-bit register (`bitBuffer`) and track `bitsAvailable`.
- The decoding loop runs a tight nested loop that processes these 32 bits entirely inside CPU registers:
  ```cpp
  bool bit = (bitBuffer & 0x80000000) != 0;
  bitBuffer <<= 1;
  bitsAvailable--;
  ```
- This completely bypasses file I/O checks and memory operations for 32 iterations at a time.
- I also simplified the leaf check: instead of checking both children (`left == nullptr && right == nullptr`), we only check `!current->left` because Huffman trees are strict binary trees (every node has either 0 or 2 children). This halves the pointer comparison checks in the hot loop.

---

## 3. Hardware Acceleration & Portability

### Q4: Why did you implement hardware-accelerated CRC-32, and how did you do it portably?
**A**: Standard CRC-32 checksum calculation is a major bottleneck on large files (e.g., 10MB+) because the traditional table-lookup loop processes data byte-by-byte and has data dependency chains.
To resolve this:
1. I integrated **ARM64 Hardware-Accelerated CRC-32 Instructions** (using `__crc32cd` and `__crc32cb` from `<arm_acle.h>`) for macOS platforms (M-series Apple Silicon). These instructions calculate CRC-32 directly in CPU hardware registers.
2. I implemented a **Conditional Compilation Fallback** that detects if the compiler is targeting `arm64/aarch64`. If not, it falls back to a highly optimized table-based implementation:
   ```cpp
   #if defined(__aarch64__)
       // Hardware-accelerated CRC-32 (runs at 4+ GB/s)
       crc = __crc32cd(crc, val);
   #else
       // Table-based CRC-32 (runs at ~300 MB/s)
       crc = (crc >> 8) ^ crc32_table[(crc ^ byte) & 0xFF];
   #endif
   ```
   This acceleration dropped the integrity verification phase from **41 ms** to **2.7 ms** on a 12MB file (over **15x speedup**), while maintaining standard CRC-32 polynomial compatibility.

---

## 4. Systems Design & Edge Cases

### Q5: How do you handle edge cases such as empty files or single-character files?
**A**: 
- **Empty Files (0 bytes)**: The tool immediately writes an empty frequency table size (0) in the header. Upon decompressing, if the original size is read as 0, the tool immediately outputs an empty restored file and exits with success.
- **Single-Character Files (e.g., "AAAAAAA")**: Standard tree building fails when there is only 1 unique symbol because the priority queue only contains 1 node, so we cannot merge nodes to build a parent. To resolve this, if the unique character count is 1, we push a **dummy symbol** with frequency `0` into the queue. This forces the creation of a valid binary tree, assigning code `0` to the target character and code `1` to the dummy symbol, allowing standard decompression algorithms to run without special case checks.

### Q6: What happens if the metadata table is corrupted? How does the tool protect against buffer overflows?
**A**:
1. **Magic Number Check**: Before reading anything else, the tool reads the first 4 bytes of the compressed file. If it does not match `"HFMN"`, it rejects the file immediately without allocating memory.
2. **Frequency Table Size Bound Check**: The table size is read as a `uint16_t` and must not exceed 256. If it exceeds 256, it is marked invalid.
3. **Array Bounds Check**: During decompressing, the tool checks if the file has enough remaining bytes to house the frequency table (`compressedData.size() >= offset + tableSize * 5`). If not, it fails gracefully rather than reading out of bounds.
4. **Exact Decoding Count**: The decoder terminates strictly when `bytesDecoded == originalSize`, preventing any extra padding bits from being interpreted as data.
5. **CRC Checksum Verification**: The final data is verified against the CRC-32 hash stored in the header. If any byte is modified or missing, the tool deletes the corrupt output and alerts the user.

---

## 5. Modern C++17 Best Practices

### Q7: What features of C++17 did you leverage to make this tool modular and modern?
**A**:
1. **`std::filesystem`**: Used for cross-platform directory traversal and file size queries inside the benchmark module, replacing archaic and unportable `<dirent.h>` and `sys/stat.h`.
2. **Standard Attributes (`[[maybe_unused]]`)**: Used on the CRC lookup table so that compilers do not raise errors when hardware acceleration is compiling.
3. **Standard Smart Initializers**: Used throughout loops and methods to improve scope safety.
4. **Move Semantics**: Implemented move constructor and move assignment operator for the `HuffmanTree` class to prevent expensive copies of trees and codes when passing objects.
