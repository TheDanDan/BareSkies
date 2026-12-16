#pragma once
// Minimal streaming zlib encoder for chunk packets: one fixed-Huffman deflate block,
// greedy LZ77 over a small set of distances (1..1024) that match Minecraft's data:
// sky-light runs (d=1), repeated block rows (d=8) and layers (d=128).
// No hash tables: ~2 KB history + ~1 KB code.
#include <stdint.h>
#include <stdbool.h>

#define DEFL_HIST 2048

typedef struct {
    uint8_t *out; int cap, n; bool ok;
    uint32_t bits; int nbits;
    uint32_t pos;            // bytes consumed
    uint32_t md, ml;         // current match: distance, length (md = 0: none)
    uint32_t a, b; int since_mod;   // Adler-32
    uint8_t hist[DEFL_HIST];
} deflate_t;

void defl_begin(deflate_t *d, uint8_t *out, int cap);
void defl_write(deflate_t *d, const void *data, int n);
// Finish the stream. Returns compressed length, or -1 if the output buffer overflowed.
int  defl_end(deflate_t *d);
