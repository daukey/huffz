#ifdef __EMSCRIPTEN__
#include <emscripten.h> 
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

#include "huffman.h"

EMSCRIPTEN_KEEPALIVE
int wasm_compress(const char *in_path, const char *out_path) {
    HuffStats stats = {0, 0};
    return huff_compress(in_path, out_path, &stats);
}

EMSCRIPTEN_KEEPALIVE
int wasm_decompress(const char *in_path, const char *out_path) {
    HuffStats stats = {0, 0};
    return huff_decompress(in_path, out_path, &stats);
}