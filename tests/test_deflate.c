// Writes (raw, compressed) pairs for tests/check_deflate.py, which inflates with zlib.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "deflate.h"

static uint32_t rng = 12345;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static deflate_t d;
static uint8_t raw[65536], comp[80000];

static void emit(FILE *f, int n) {
    defl_begin(&d, comp, sizeof comp);
    // Feed in random-sized pieces to exercise streaming.
    for (int i = 0; i < n; ) { int k = 1 + (int)(rnd() % 700); if (i + k > n) k = n - i; defl_write(&d, raw + i, k); i += k; }
    int c = defl_end(&d);
    if (c < 0) { fprintf(stderr, "overflow\n"); exit(1); }
    fwrite(&n, 4, 1, f); fwrite(raw, 1, n, f);
    fwrite(&c, 4, 1, f); fwrite(comp, 1, c, f);
}

int main(int argc, char **argv) {
    FILE *f = fopen(argc > 1 ? argv[1] : "deflate_cases.bin", "wb");
    if (!f) return 1;
    for (int t = 0; t < 400; t++) {
        int n = (int)(rnd() % 40000);
        int kind = t % 5;
        for (int i = 0; i < n; i++) {
            switch (kind) {
            case 0: raw[i] = (uint8_t)rnd(); break;                       // incompressible
            case 1: raw[i] = 0xFF; break;                                 // sky light
            case 2: raw[i] = (uint8_t)((rnd() % 50) ? raw[i ? i - 1 : 0] : rnd()); break;  // runs
            case 3: raw[i] = i >= 8 && rnd() % 9 ? raw[i - 8] : (uint8_t)rnd(); break;    // repeated longs
            default: raw[i] = i >= 128 && rnd() % 5 ? raw[i - 128] : (uint8_t)(rnd() & 0x33); break;
            }
        }
        emit(f, n);
    }
    raw[0] = 7; emit(f, 0); emit(f, 1);                                    // edge sizes
    for (int i = 0; i < 300; i++) raw[i] = 0xAB; emit(f, 300);             // match > 258
    fclose(f);
    printf("deflate cases written\n");
    return 0;
}
