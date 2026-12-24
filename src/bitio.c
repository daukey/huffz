#include "bitio.h"

void bw_init(BitWriter *bw, FILE *file) {
    bw->file = file;
    bw->buffer = 0;
    bw->bit_count = 0;
}
// 
void bw_write_bit(BitWriter *bw, int bit) {
    bw->buffer = (uint8_t)((bw->buffer << 1) | (bit & 1));
    bw->bit_count++;

    if (bw->bit_count == 8) {
        fputc(bw->buffer, bw->file);
        bw->buffer = 0;
        bw->bit_count = 0;
    }
}

void bw_flush(BitWriter *bw) {
    if (bw->bit_count > 0) {
        bw->buffer = (uint8_t)(bw->buffer << (8 - bw->bit_count));
        fputc(bw->buffer, bw->file);
        bw->buffer = 0;
        bw->bit_count = 0;
    }
}

void br_init(BitReader *br, FILE *file) {
    br->file = file;
    br->buffer = 0;
    br->bit_count = 0;
}

int br_read_bit(BitReader *br) {
    if (br->bit_count == 0) {
        int byte = fgetc(br->file);
        if (byte == EOF) {
            return -1;
        }
        br->buffer = (uint8_t)byte;
        br->bit_count = 8;
    }

    br->bit_count--;
    return (br->buffer >> br->bit_count) & 1;
}