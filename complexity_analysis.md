# Algorithmic Complexity Analysis

This document provides a formal complexity analysis of the algorithms and operations implemented in the File Compression Tool.

---

## 1. Character Frequency Calculation

Before building the Huffman tree, the tool must count the occurrences of each byte value in the input stream.

### Time Complexity: $\mathcal{O}(M)$
- **Mechanism**: The tool reads the entire input file (or buffer) of size $M$ bytes. It iterates through the input bytes exactly once.
- **Lookup**: An array of size 256 (`std::array<uint32_t, 256>`) is used to store counts. Indexing into this array by byte value is a constant-time $\mathcal{O}(1)$ operation.
- **Total Work**: $M \times \mathcal{O}(1) = \mathcal{O}(M)$.

### Space Complexity: $\mathcal{O}(1)$ (Auxiliary)
- **Mechanism**: The frequency counts are stored in a fixed-size array of 256 elements, which consumes $256 \times 4\text{ bytes} = 1024\text{ bytes}$ of memory. This is independent of the input size $M$.

---

## 2. Huffman Tree Construction

The Huffman tree is constructed by merging the two nodes with the lowest frequencies iteratively until only one root node remains.

### Time Complexity: $\mathcal{O}(N \log N)$
- **Alphabet Size ($N$)**: The number of unique symbols in the file. Since the input is byte-oriented, $N \le 256$.
- **Heap Initialization**: Inserting $N$ unique characters into a priority queue (min-heap) takes $N \times \mathcal{O}(\log N) = \mathcal{O}(N \log N)$.
- **Iterative Merging**: In each step, the two lowest-frequency nodes are removed from the heap, merged into a parent node, and the parent is pushed back.
  - Removing a node from the heap: $\mathcal{O}(\log N)$
  - Inserting the parent node: $\mathcal{O}(\log N)$
  - Since we merge two nodes into one, this step is repeated $N - 1$ times.
  - The total merging cost is $(N-1) \times 3\mathcal{O}(\log N) = \mathcal{O}(N \log N)$.
- **Total Complexity**: $\mathcal{O}(N \log N)$. Given $N \le 256$, this operation completes in microseconds ($< 0.05\text{ ms}$).

### Space Complexity: $\mathcal{O}(N)$
- **Mechanism**: We create a tree node for each unique symbol ($N$ leaf nodes) and $N-1$ internal parent nodes.
- **Total Nodes**: $2N - 1$ nodes.
- **Storage**: Since $N \le 256$, the tree contains at most 511 nodes. Each node occupies 24 bytes, resulting in $< 13\text{ KB}$ of tree allocation.

---

## 3. Huffman Code Generation (DFS Traversal)

Once the tree is built, a Depth-First Search (DFS) traversal generates the binary code string for each leaf.

### Time Complexity: $\mathcal{O}(N)$
- **Mechanism**: The DFS visits every node in the tree exactly once.
- **Total Nodes**: $2N - 1$.
- **Total Work**: $\mathcal{O}(N)$ operations, as each node involves simple recursive steps and string accumulation. Since $N \le 256$, this is practically instantaneous.

### Space Complexity: $\mathcal{O}(N \times L)$
- **Mechanism**: The codes are stored in a flat array of size 256 (`std::vector<std::string>`).
- **Code Length ($L$)**: The length of the longest code. For a balanced tree, $L \approx \log_2(N) \le 8$. In the worst-case (completely skewed frequencies, such as a Fibonacci sequence), $L \le 40$.
- **Total Space**: $256 \times \text{average length} \approx \text{less than } 2\text{ KB}$.

---

## 4. Bit-level Encoding (Compression)

During compression, the input stream is read again, and each character is replaced by its corresponding variable-length Huffman code.

### Time Complexity: $\mathcal{O}(M)$
- **Mechanism**: The tool iterates through the $M$ bytes of input data.
- **Lookup**: To avoid hash map overhead ($\mathcal{O}(1)$ average but with hash collision potential), a pre-calculated index-mapped flat array of size 256 is used. Character lookup is an absolute $O(1)$ memory dereference.
- **Bit Packing**: Writing the code bits into a 64-bit register (`bitBuffer_`) uses bitwise shifts and bitwise-OR operations.
  - If we write bits in bulk (using bit-shifts rather than bit-by-bit loops), the write is $\mathcal{O}(1)$ per character.
- **Total Work**: $M \times \mathcal{O}(1) = \mathcal{O}(M)$.

### Space Complexity: $\mathcal{O}(1)$ (Auxiliary)
- **Mechanism**: The bit writer uses a fixed-size buffer (e.g., 64 KB) to write data block-by-block. No copy of the encoded stream is kept in RAM.

---

## 5. Bit-level Decoding (Decompression)

Decoding is performed by reading bits from the compressed file and traversing the Huffman tree from the root until a leaf node is encountered.

### Time Complexity: $\mathcal{O}(M \times \bar{L}) \approx \mathcal{O}(M)$
- **Average Code Length ($\bar{L}$)**: The average number of bits per character. By definition, $\bar{L} < 8$.
- **Work Per Character**: For each reconstructed character, we perform $\bar{L}$ tree traversals. Since $\bar{L}$ is bounded (typically $4$ to $5$ bits/symbol), the time to decode each character is constant.
- **Decoding Loop**: Optimized by loading 32-bit blocks into a CPU register to bypass stream overhead and cache misses, running in $O(1)$ per bit.
- **Total Work**: $M \times \bar{L} \times \mathcal{O}(1) = \mathcal{O}(M)$.

### Space Complexity: $\mathcal{O}(1)$ (Auxiliary)
- **Mechanism**: The decompressor allocates a single block of memory of size $M$ to store the restored bytes. It does not require dynamic buffers or copy streams, fitting comfortably under the 100 MB RAM budget.

---

## Summary Table

| Phase | Time Complexity | Space Complexity (Auxiliary) | Primary Bottleneck |
|---|---|---|---|
| Freq Counting | $\mathcal{O}(M)$ | $\mathcal{O}(1)$ | RAM memory bandwidth |
| Build Tree | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | CPU register allocation |
| Code Gen | $\mathcal{O}(N)$ | $\mathcal{O}(N \times L)$ | Recursion depth (negligible) |
| File Write (Comp) | $\mathcal{O}(M)$ | $\mathcal{O}(1)$ | Disk write speed |
| File Read (Decomp)| $\mathcal{O}(M)$ | $\mathcal{O}(M)$ | Disk read speed |
| Bitstream Decode | $\mathcal{O}(M)$ | $\mathcal{O}(1)$ | CPU Branch Mispredictions |
