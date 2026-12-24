#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "huffman.h"
#include "heap.h"
#include "bitio.h"

#define IO_BUF_SIZE 4096

typedef struct {
    char bits[ALPHABET_SIZE];
    int len;
} HuffCode;

static HuffNode *create_node(uint8_t byte, uint64_t freq, HuffNode *left, HuffNode *right) {
    HuffNode *node = (HuffNode *)malloc(sizeof(HuffNode));
    if (!node) {
        return NULL;
    }
    node->byte = byte;
    node->freq = freq;
    node->left = left;
    node->right = right;
    return node;
}

static void free_tree(HuffNode *node) {
    if (!node) {
        return;
    }
    free_tree(node->left);
    free_tree(node->right);
    free(node);
}

static HuffNode *build_tree(const uint64_t freq[ALPHABET_SIZE]) {
    MinHeap heap;
    heap_init(&heap);

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (freq[i] > 0) {
            HuffNode *node = create_node((uint8_t)i, freq[i], NULL, NULL);
            if (!node) {
                while (heap.size > 0) {
                    free_tree(heap_pop(&heap));
                }
                return NULL;
            }
            heap_push(&heap, node);
        }
    }

    if (heap.size == 0) {
        return NULL;
    }

    while (heap.size > 1) {
        HuffNode *left = heap_pop(&heap);
        HuffNode *right = heap_pop(&heap);
        HuffNode *parent = create_node(0, left->freq + right->freq, left, right);
        if (!parent) {
            free_tree(left);
            free_tree(right);
            while (heap.size > 0) {
                free_tree(heap_pop(&heap));
            }
            return NULL;
        }
        heap_push(&heap, parent);
    }

    return heap_pop(&heap);
}

static void generate_codes(const HuffNode *node, char *path, int depth, HuffCode codes[ALPHABET_SIZE]) {
    if (!node) {
        return;
    }

    if (!node->left && !node->right) {
        if (depth == 0) {
            // Single unique byte case (e.g., "aaaaa")
            codes[node->byte].bits[0] = '0';
            codes[node->byte].bits[1] = '\0';
            codes[node->byte].len = 1;
        } else {
            memcpy(codes[node->byte].bits, path, (size_t)depth);
            codes[node->byte].bits[depth] = '\0';
            codes[node->byte].len = depth;
        }
        return;
    }

    path[depth] = '0';
    generate_codes(node->left, path, depth + 1, codes);

    path[depth] = '1';
    generate_codes(node->right, path, depth + 1, codes);
}

int huff_compress(const char *input_path, const char *output_path, HuffStats *stats) {
    FILE *in = fopen(input_path, "rb");
    if (!in) {
        fprintf(stderr, "Error: Failed to open input file: %s\n", input_path);
        return -1;
    }

    uint64_t freq[ALPHABET_SIZE] = {0};
    uint64_t total_bytes = 0;
    uint8_t buf[IO_BUF_SIZE];
    size_t bytes_read;

    // Pass 1: Count byte frequencies
    while ((bytes_read = fread(buf, 1, sizeof(buf), in)) > 0) {
        for (size_t i = 0; i < bytes_read; i++) {
            freq[buf[i]]++;
        }
        total_bytes += bytes_read;
    }

    uint16_t unique_count = 0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (freq[i] > 0) {
            unique_count++;
        }
    }

    FILE *out = fopen(output_path, "wb");
    if (!out) {
        fprintf(stderr, "Error: Failed to create output file: %s\n", output_path);
        fclose(in);
        return -1;
    }

    // Write header: [MAGIC(4)] [ORIGINAL_SIZE(8)] [UNIQUE_COUNT(2)] [BYTE(1) + FREQ(8)]*N
    fwrite(HUFFZ_MAGIC, 1, 4, out);
    fwrite(&total_bytes, sizeof(uint64_t), 1, out);
    fwrite(&unique_count, sizeof(uint16_t), 1, out);

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (freq[i] > 0) {
            uint8_t b = (uint8_t)i;
            fwrite(&b, sizeof(uint8_t), 1, out);
            fwrite(&freq[i], sizeof(uint64_t), 1, out);
        }
    }

    if (total_bytes > 0) {
        HuffNode *root = build_tree(freq);
        if (!root) {
            fprintf(stderr, "Error: Memory allocation failed (Huffman tree).\n");
            fclose(in);
            fclose(out);
            return -1;
        }

        HuffCode codes[ALPHABET_SIZE];
        memset(codes, 0, sizeof(codes));
        char path[ALPHABET_SIZE];
        generate_codes(root, path, 0, codes);

        // Pass 2: Pack variable-length bit codes to disk
        rewind(in);
        BitWriter bw;
        bw_init(&bw, out);

        while ((bytes_read = fread(buf, 1, sizeof(buf), in)) > 0) {
            for (size_t i = 0; i < bytes_read; i++) {
                const HuffCode *c = &codes[buf[i]];
                for (int k = 0; k < c->len; k++) {
                    bw_write_bit(&bw, c->bits[k] == '1');
                }
            }
        }

        bw_flush(&bw);
        free_tree(root);
    }

    if (stats) {
        stats->input_bytes = total_bytes;
        long out_size = ftell(out);
        stats->output_bytes = (out_size > 0) ? (uint64_t)out_size : 0;
    }

    fclose(in);
    fclose(out);
    return 0;
}

int huff_decompress(const char *input_path, const char *output_path, HuffStats *stats) {
    FILE *in = fopen(input_path, "rb");
    if (!in) {
        fprintf(stderr, "Error: Failed to open archive file: %s\n", input_path);
        return -1;
    }

    char magic[4];
    if (fread(magic, 1, 4, in) != 4 || memcmp(magic, HUFFZ_MAGIC, 4) != 0) {
        fprintf(stderr, "Error: Invalid huffz file format.\n");
        fclose(in);
        return -1;
    }

    uint64_t original_size = 0;
    uint16_t unique_count = 0;
    if (fread(&original_size, sizeof(uint64_t), 1, in) != 1 ||
        fread(&unique_count, sizeof(uint16_t), 1, in) != 1 ||
        unique_count > ALPHABET_SIZE) {
        fprintf(stderr, "Error: Corrupted file header.\n");
        fclose(in);
        return -1;
    }

    uint64_t freq[ALPHABET_SIZE] = {0};
    for (uint16_t i = 0; i < unique_count; i++) {
        uint8_t b = 0;
        uint64_t f = 0;
        if (fread(&b, sizeof(uint8_t), 1, in) != 1 ||
            fread(&f, sizeof(uint64_t), 1, in) != 1) {
            fprintf(stderr, "Error: Failed to read frequency table.\n");
            fclose(in);
            return -1;
        }
        freq[b] = f;
    }

    FILE *out = fopen(output_path, "wb");
    if (!out) {
        fprintf(stderr, "Error: Failed to create output file: %s\n", output_path);
        fclose(in);
        return -1;
    }

    if (original_size > 0) {
        HuffNode *root = build_tree(freq);
        if (!root) {
            fprintf(stderr, "Error: Failed to rebuild Huffman tree.\n");
            fclose(in);
            fclose(out);
            return -1;
        }

        if (!root->left && !root->right) {
            // Single unique byte file case
            for (uint64_t i = 0; i < original_size; i++) {
                fputc(root->byte, out);
            }
        } else {
            BitReader br;
            br_init(&br, in);
            uint64_t written = 0;
            const HuffNode *curr = root;

            while (written < original_size) {
                int bit = br_read_bit(&br);
                if (bit == -1) {
                    fprintf(stderr, "Error: Unexpected end of archive file.\n");
                    free_tree(root);
                    fclose(in);
                    fclose(out);
                    return -1;
                }

                curr = (bit == 0) ? curr->left : curr->right;
                if (!curr->left && !curr->right) {
                    fputc(curr->byte, out);
                    written++;
                    curr = root;
                }
            }
        }

        free_tree(root);
    }

    if (stats) {
        fseek(in, 0, SEEK_END);
        long in_size = ftell(in);
        stats->input_bytes = (in_size > 0) ? (uint64_t)in_size : 0;
        stats->output_bytes = original_size;
    }

    fclose(in);
    fclose(out);
    return 0;
}