#include "deflate.h"

static const uint16_t LBASE[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
static const uint8_t  LEXT[29]  = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
static const uint16_t DBASE[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
static const uint8_t  DEXT[30]  = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
static const uint16_t CAND[] = { 1, 2, 3, 4, 8, 16, 32, 64, 128, 256, 512, 1024 };

static void put_bits(deflate_t *d, uint32_t v, int n) {          // LSB-first
    d->bits |= v << d->nbits;
    d->nbits += n;
    while (d->nbits >= 8) {
        if (d->n < d->cap) d->out[d->n++] = (uint8_t)d->bits; else d->ok = false;
        d->bits >>= 8;
        d->nbits -= 8;
    }
}

static void put_code(deflate_t *d, uint32_t code, int n) {        // Huffman codes are MSB-first
    uint32_t r = 0;
    for (int i = 0; i < n; i++) { r = (r << 1) | (code & 1); code >>= 1; }
    put_bits(d, r, n);
}

static void put_sym(deflate_t *d, int s) {                         // fixed literal/length tree
    if (s < 144)      put_code(d, 0x30 + s, 8);
    else if (s < 256) put_code(d, 0x190 + (s - 144), 9);
    else if (s < 280) put_code(d, s - 256, 7);
    else              put_code(d, 0xC0 + (s - 280), 8);
}

static void put_match(deflate_t *d, uint32_t len, uint32_t dist) {
    int i = 28;
    while (LBASE[i] > len) i--;
    put_sym(d, 257 + i);
    if (LEXT[i]) put_bits(d, len - LBASE[i], LEXT[i]);
    int j = 29;
    while (DBASE[j] > dist) j--;
    put_code(d, (uint32_t)j, 5);
    if (DEXT[j]) put_bits(d, dist - DBASE[j], DEXT[j]);
}

static inline uint8_t hist_at(const deflate_t *d, uint32_t p) { return d->hist[p & (DEFL_HIST - 1)]; }

// Emit the pending match (or its bytes as literals if too short).
static void flush_match(deflate_t *d) {
    if (!d->md) return;
    if (d->ml >= 3) put_match(d, d->ml, d->md);
    else for (uint32_t k = d->ml; k > 0; k--) put_sym(d, hist_at(d, d->pos - k));
    d->md = 0; d->ml = 0;
}

void defl_begin(deflate_t *d, uint8_t *out, int cap) {
    d->out = out; d->cap = cap; d->n = 0; d->ok = true;
    d->bits = 0; d->nbits = 0; d->pos = 0; d->md = 0; d->ml = 0;
    d->a = 1; d->b = 0; d->since_mod = 0;
    put_bits(d, 0x78, 8); put_bits(d, 0x01, 8);   // zlib header (no dict, fastest)
    put_bits(d, 1, 1);                             // BFINAL
    put_bits(d, 1, 2);                             // BTYPE = fixed Huffman
}

void defl_write(deflate_t *d, const void *data, int n) {
    const uint8_t *p = (const uint8_t *)data;
    for (int i = 0; i < n; i++) {
        uint8_t c = p[i];
        d->a += c; d->b += d->a;
        if (++d->since_mod == 5552) { d->a %= 65521; d->b %= 65521; d->since_mod = 0; }

        if (d->md && d->ml < 258 && hist_at(d, d->pos - d->md) == c) {
            d->ml++;
        } else {
            flush_match(d);
            for (unsigned k = 0; k < sizeof(CAND) / sizeof(CAND[0]); k++) {
                uint32_t dist = CAND[k];
                if (dist > d->pos) break;
                if (hist_at(d, d->pos - dist) == c) { d->md = dist; d->ml = 1; break; }
            }
            if (!d->md) put_sym(d, c);
        }
        d->hist[d->pos & (DEFL_HIST - 1)] = c;
        d->pos++;
    }
}

int defl_end(deflate_t *d) {
    flush_match(d);
    put_sym(d, 256);                               // end of block
    if (d->nbits) put_bits(d, 0, 8 - d->nbits);    // byte-align
    uint32_t a = d->a % 65521, b = d->b % 65521;
    put_bits(d, (b >> 8) & 0xFF, 8); put_bits(d, b & 0xFF, 8);   // Adler-32, big-endian
    put_bits(d, (a >> 8) & 0xFF, 8); put_bits(d, a & 0xFF, 8);
    return d->ok ? d->n : -1;
}
