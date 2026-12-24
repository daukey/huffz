# huffz

A zero-dependency, lossless file compression CLI tool written from scratch in pure C using **Huffman Coding**.

## What It Does

`huffz` compresses any text or binary file without losing a single bit of data and restores it byte-for-byte to its original state.

How it works under the hood:
- Scans the input file and builds a frequency table for all 256 possible byte values.
- Uses a custom **Min-Heap** to construct an optimal prefix-free binary tree, assigning shorter bit codes to frequent bytes and longer codes to rare ones.
- Packs the resulting variable-length codes bit-by-bit into a compact `.huffz` binary archive.

Decompressing a `.huffz` archive reconstructs the exact Huffman tree from its header and restores the original file with identical SHA-256 checksums.

---

## Build & Usage

### 1. Build

**With Make (Windows / MinGW):**
```bash
mingw32-make
```
*(Outputs the binary to `build/huffz.exe`.)*

**With GCC directly (Linux / macOS / Windows):**
```bash
gcc -O2 -Wall -Wextra -Iinclude src/main.c src/huffman.c src/heap.c src/bitio.c -o huffz
```

### 2. Run

**Compress a file (`-c`):**
```bash
./build/huffz.exe -c samples/test.txt out/test.huffz
```

**Decompress an archive (`-d`):**
```bash
./build/huffz.exe -d out/test.huffz out/decoded.txt
```

### 3. Test & Clean

```bash
mingw32-make test   # Build, compress, and decompress samples/test.txt
mingw32-make clean  # Remove build/ and out/ directories
```

---

## Benchmark (`samples/test.txt`)

| Operation | Input Size | Output Size | Space Saved | Time |
| :--- | :---: | :---: | :---: | :---: |
| Compress (`-c`) | 64,200 bytes | 36,048 bytes | **43.85%** | 1.00 ms |
| Decompress (`-d`) | 36,048 bytes | 64,200 bytes | Lossless (SHA-256 verified) | 2.00 ms |

---

## Architecture

- **Min-Heap (`heap.c`):** Extracts the lowest-frequency nodes in `O(log n)` time to build the Huffman tree.
- **Bit-Level I/O (`bitio.c`):** Buffers individual bits using bitwise operations (`<<`, `|`, `>>`) and handles byte alignment/padding flush.
- **Custom `.huffz` Format (`huffman.c`):** Stores a `HUFZ` magic header, original file size, and a compact frequency table containing only present bytes. Safely handles edge cases like empty files and single-symbol files.

```text
huffz/
├── include/          # Public headers (bitio.h, heap.h, huffman.h)
├── src/              # Core engine & CLI (bitio.c, heap.c, huffman.c, main.c)
├── samples/test.txt  # Sample input file
└── Makefile          # Build, test, and clean targets
```