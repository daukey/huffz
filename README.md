# huffz

[![Live Demo](https://img.shields.io/badge/Live%20Demo-WebAssembly-58a6ff?style=for-the-badge&logo=webassembly&logoColor=white)](https://daukey.github.io/huffz/)
[![Language](https://img.shields.io/badge/Language-C11-blue?style=for-the-badge&logo=c&logoColor=white)](#)

A lightweight, zero-dependency lossless file compression CLI tool written in pure C using **Huffman Coding**, complete with a client-side **WebAssembly (WASM)** live demo.

👉 **Try it in your browser (no server upload):** [https://daukey.github.io/huffz/](https://daukey.github.io/huffz/)

---

## How It Works

### Compression (`-c`)
1. **Frequency Analysis:** Scans the input stream and counts occurrences of all 256 possible byte values in a direct-addressed array (`uint64_t[256]`).
2. **Tree Construction:** Pushes all active symbols into an array-based **Min-Heap** and repeatedly merges the two lowest-frequency nodes until a single Huffman binary tree remains.
3. **Prefix Code Generation:** Runs a recursive DFS over the tree (`0` for left, `1` for right) to generate prefix-free variable-length bit codes — frequent bytes get shorter codes.
4. **Header & Bitwise Encoding:** Writes the `.huffz` header (magic signature `HUFZ`, original file metadata, and symbol frequencies) followed by the packed bitstream using a 4 KB buffered `BitWriter`.

### Decompression (`-d`)
1. **Validation & Tree Rebuild:** Verifies the `HUFZ` magic signature, reads the stored frequency table, and deterministically reconstructs the exact same Huffman tree.
2. **Bitwise Decoding:** Streams bits through `BitReader` and walks the tree from root to leaf, emitting each original byte until the exact original byte count is restored.

---

## Project Structure

```text
huffz/
├── .github/
│   └── workflows/
│       └── pages.yml        # Automated Emscripten WASM build & GitHub Pages deploy
├── include/                 # Header files (huffman.h, heap.h, bitio.h)
├── src/
│   ├── main.c               # CLI entry point
│   ├── huffman.c            # Frequency analysis, tree builder, compress/decompress
│   ├── heap.c               # Array-based Min-Heap priority queue
│   └── bitio.c              # Bit-level buffered file I/O
├── web/
│   ├── wasm_bridge.c        # Emscripten C-to-JS exported bindings
│   └── index.html           # Browser drag-and-drop UI & header frequency viewer
├── samples/
│   └── test.txt             # Sample text file for benchmarking
└── Makefile
```

---

## Build & Usage (CLI)

### Build

```bash
make
```

Or compile manually with GCC:

```bash
gcc -O2 -Wall -Wextra -Iinclude src/main.c src/huffman.c src/heap.c src/bitio.c -o huffz
```

### Usage

```bash
# Compress a file
./huffz -c samples/test.txt output.huffz

# Decompress an archive
./huffz -d output.huffz restored.txt
```

---

## Benchmark

Tested on `samples/test.txt` with verified **SHA-256** lossless round-trip integrity:

| Metric | Value |
| :--- | :--- |
| **Input Size** | 64,200 bytes |
| **Compressed Size** | 36,048 bytes |
| **Space Savings** | **43.85%** |
| **Compression Time** | ~1.00 ms |
| **Decompression Time** | ~2.00 ms |
| **Integrity** | Lossless (SHA-256 verified) |

---

## Algorithm & Complexity

Let $N$ be the input file size in bytes and $k \le 256$ be the number of unique byte symbols.

| Stage | Data Structure | Time Complexity |
| :--- | :--- | :--- |
| **Frequency Analysis** | Direct-addressed array (`uint64_t[256]`) | `O(N)` |
| **Tree Construction** | Array-based Min-Heap (Priority Queue) | `O(k log k)` |
| **Code Generation** | Binary Tree + Recursive DFS | `O(k)` |
| **Encoding / Decoding** | Buffered Bitwise I/O + Tree Traversal | `O(N)` |

Because $k$ is bounded by 256, tree construction runs in effectively constant time, making overall compression and decompression strictly linear `O(N)` with constant memory overhead.

---

## WebAssembly Demo Architecture

The browser demo at [daukey.github.io/huffz](https://daukey.github.io/huffz/) does not reimplement Huffman coding in JavaScript. Instead:

1. GitHub Actions compiles `src/huffman.c`, `src/heap.c`, `src/bitio.c`, and `web/wasm_bridge.c` into `huffz.wasm` + `huffz.js` using Emscripten.
2. Dropped files or sandbox text are written into Emscripten's virtual `MEMFS` filesystem.
3. The compiled C functions execute directly inside the browser tab, and the UI parses the generated `.huffz` binary header to display top byte frequencies.