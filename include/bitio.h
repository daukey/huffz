#ifndef BITIO_H
#define BITIO_H

#include <stdio.h>
#include <stdint.h>

typedef struct {
    FILE *file;
    uint8_t buffer;
    int bit_count;
} BitWriter;

typedef struct {
    FILE *file;
    uint8_t buffer;
    int bit_count;
} BitReader;

void bw_init(BitWriter *bw, FILE *file);
void bw_write_bit(BitWriter *bw, int bit);
void bw_flush(BitWriter *bw);

void br_init(BitReader *br, FILE *file);
int br_read_bit(BitReader *br); //0, 1 or if file ends it returns -1

#endif