#include <stdio.h>
#include <string.h>
#include <time.h>
#include <inttypes.h>
#include "huffman.h"

static void print_usage(const char *prog) {
    printf("huffz - Lossless Huffman File Compressor\n\n");
    printf("Usage:\n");
    printf("  %s -c <input> <output.huffz>   Compress a file\n", prog);
    printf("  %s -d <input.huffz> <output>   Decompress an archive\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    const char *mode = argv[1];
    const char *in_path = argv[2];
    const char *out_path = argv[3];

    if (strcmp(in_path, out_path) == 0) {
        fprintf(stderr, "Error: Input and output paths cannot be the same.\n");
        return 1;
    }

    HuffStats stats = {0, 0};
    clock_t start = clock();
    int res = -1;

    if (strcmp(mode, "-c") == 0) {
        res = huff_compress(in_path, out_path, &stats);
        if (res != 0) {
            return 1;
        }

        double elapsed_ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
        double saved_pct = 0.0;
        if (stats.input_bytes > 0) {
            saved_pct = (1.0 - (double)stats.output_bytes / (double)stats.input_bytes) * 100.0;
        }

        printf("[huffz] Compression complete (%.2f ms)\n", elapsed_ms);
        printf("  Input  : %" PRIu64 " bytes\n", stats.input_bytes);
        printf("  Output : %" PRIu64 " bytes\n", stats.output_bytes);
        printf("  Saved  : %.2f%%\n", saved_pct);

    } else if (strcmp(mode, "-d") == 0) {
        res = huff_decompress(in_path, out_path, &stats);
        if (res != 0) {
            return 1;
        }

        double elapsed_ms = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
        printf("[huffz] Decompression complete (%.2f ms)\n", elapsed_ms);
        printf("  Archive: %" PRIu64 " bytes\n", stats.input_bytes);
        printf("  Output : %" PRIu64 " bytes\n", stats.output_bytes);

    } else {
        fprintf(stderr, "Error: Invalid flag '%s'.\n\n", mode);
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}