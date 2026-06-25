# File Compression Tool (Huffman Coding)

A high-performance, production-grade command-line utility written in modern C++17 that implements lossless file compression and decompression using Huffman Coding. The project features optimized custom bit-level stream handlers, hardware-accelerated CRC-32 integrity verification, and detailed diagnostics.

## Features

- **Lossless Text Compression**: Compresses files while ensuring 100% byte-for-byte fidelity upon restoration.
- **High-Performance Bit I/O**: Custom `BitWriter` and `BitReader` using 64-bit and 32-bit registers for bulk bit manipulation.
- **Hardware-Accelerated CRC-32**: Leverages ARM64 hardware instructions on macOS (Apple Silicon) for ultra-fast data integrity checksums (with a portable table-based fallback for other platforms).
- **Diagnostics and Stats**: Displays character frequencies, entropy, average code length, and compression ratio.
- **Visualizer**: Generates a clean ASCII tree representation of the Huffman Tree.
- **Benchmark Mode**: Runs a automated benchmark across directories, analyzing processing time, file sizes, and verification status.
- **Test Suite**: Robust test suite with 100+ fuzzed and edge-case assertions (empty files, single-symbol files, corruption detection).

---

## Architecture Diagram

The utility is structured as a series of modular components, decoupling I/O and tree building from high-level orchestrators:

```mermaid
graph TD
    CLI[main.cpp CLI Entry] -->|invokes| Comp[Compressor]
    CLI -->|invokes| Decomp[Decompressor]
    CLI -->|invokes| Bench[Benchmark Runner]

    Comp -->|builds| Tree[HuffmanTree]
    Comp -->|reads/writes| FM[FileManager]
    Comp -->|packs bits| BW[BitWriter]

    Decomp -->|rebuilds| Tree
    Decomp -->|reads/writes| FM
    Decomp -->|unpacks bits| BR[BitReader]

    FM -->|Hardware Accelerated / Fallback| CRC[CRC32 Checksum Engine]
```

---

## File Format Spec (`.huff`)

The compressed file is packed using a binary structure designed to minimize header size while ensuring safe reconstruction:

```
+-----------------------------------+-----------------------------------+
|  Magic Number ("HFMN" - 4 bytes)  |  Original File Size (8 bytes)     |
+-----------------------------------+-----------------------------------+
|  CRC-32 Checksum (4 bytes)        |  Freq Table Entry Count (2 bytes) |
+-----------------------------------+-----------------------------------+
|  Alphabet entries (Table Size * 5 bytes):                             |
|  For each entry: [uint8_t character] [uint32_t frequency]             |
+-----------------------------------+-----------------------------------+
|  Encoded Huffman Bitstream (variable length)                         |
+-----------------------------------+-----------------------------------+
```

---

## Build Instructions

### Prerequisites
- CMake 3.12 or higher
- A compiler supporting C++17 (e.g., GCC 7+, Clang 5+, MSVC 2017+)

### Compiling
Run the following commands in the project root:

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

This compiles:
1. `huffman`: The primary CLI tool.
2. `huffman_tests`: The Google Test suite.

---

## Sample Commands

### 1. Compression (with Statistics and Visualizer)
```bash
./huffman compress sample_data/short.txt short.huff --stats --visualize
```

### 2. Decompression
```bash
./huffman decompress short.huff restored.txt
```

### 3. Directory Benchmarking
```bash
./huffman benchmark ../sample_data
```

---

## Benchmark Results (12.0 MB Input File)

On Apple Silicon (macOS), the following results were recorded:

| Phase | Duration (ms) | Speed (MB/s) |
|---|---|---|
| Read Input File | 15.3 ms | 780 MB/s |
| Frequency Counting | 9.0 ms | 1330 MB/s |
| Checksum Calculation (Hardware CRC) | 2.7 ms | 4400 MB/s |
| Huffman Tree Construction | 0.02 ms | N/A |
| Bitstream Encoding (Bulk Shift) | 48.6 ms | 247 MB/s |
| **Total Compression Time** | **75.8 ms** | **158 MB/s** |
| **Total Decompression Time** | **57.0 ms** | **210 MB/s** |

*Decompression bitstream decoding is optimized to execute at ~38 ms (approx. 315 MB/s) by unpacking bit batches inside a 32-bit CPU register.*

---

## Complexity Analysis Summary

- **Tree Construction**: $O(N \log N)$ where $N$ is the alphabet size ($N \le 256$).
- **Encoding**: $O(M)$ where $M$ is the size of the input file in bytes. Flat index-mapped array guarantees $O(1)$ code lookup for each character.
- **Decoding**: $O(M)$ bit-by-bit traversal. Optimization processes 32-bit registers sequentially to reduce branch prediction failures.
- **Memory Consumption**: $< 100\text{ MB}$ RAM. Uses zero-copy memory mapping or buffered reads.

*For detailed complexity proofs, refer to [complexity_analysis.md](file:///Users/energeticboy/Desktop/file%20compress/complexity_analysis.md).*
*For technical review details, refer to [interview_qna.md](file:///Users/energeticboy/Desktop/file%20compress/interview_qna.md).*
# file-compressor
