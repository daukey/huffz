#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>

#define HUFFZ_MAGIC "HUFZ"
#define ALPHABET_SIZE 256

typedef struct HuffNode {
    uint8_t byte;
    uint64_t freq;
    struct HuffNode *left;
    struct HuffNode *right;
} HuffNode;

typedef struct {
    uint64_t input_bytes;
    uint64_t output_bytes;
} HuffStats;

int huff_compress(const char *input_path, const char *output_path, HuffStats *stats);
int huff_decompress(const char *input_path, const char *output_path, HuffStats *stats);

#endif