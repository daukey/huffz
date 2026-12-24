#ifndef HEAP_H
#define HEAP_H

#include "huffman.h"

typedef struct {
    HuffNode *nodes[ALPHABET_SIZE];
    int size;
} MinHeap;

void heap_init(MinHeap *heap);
void heap_push(MinHeap *heap, HuffNode *node);
HuffNode *heap_pop(MinHeap *heap);

#endif