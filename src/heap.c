#include <stddef.h>
#include "heap.h"

static void swap_nodes(HuffNode **a, HuffNode **b) {
    HuffNode *tmp = *a;
    *a = *b;
    *b = tmp;
}

void heap_init(MinHeap *heap) {
    heap->size = 0;
}

void heap_push(MinHeap *heap, HuffNode *node) {
    if (heap->size >= ALPHABET_SIZE) {
        return;
    }

    int i = heap->size++;
    heap->nodes[i] = node;

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (heap->nodes[i]->freq < heap->nodes[parent]->freq) {
            swap_nodes(&heap->nodes[i], &heap->nodes[parent]);
            i = parent;
        } else {
            break;
        }
    }
}

HuffNode *heap_pop(MinHeap *heap) {
    if (heap->size == 0) {
        return NULL;
    }

    HuffNode *min_node = heap->nodes[0];
    heap->size--;

    if (heap->size > 0) {
        heap->nodes[0] = heap->nodes[heap->size];

        int i = 0;
        while (1) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;

            if (left < heap->size && heap->nodes[left]->freq < heap->nodes[smallest]->freq) {
                smallest = left;
            }
            if (right < heap->size && heap->nodes[right]->freq < heap->nodes[smallest]->freq) {
                smallest = right;
            }

            if (smallest != i) {
                swap_nodes(&heap->nodes[i], &heap->nodes[smallest]);
                i = smallest;
            } else {
                break;
            }
        }
    }
    return min_node;
}