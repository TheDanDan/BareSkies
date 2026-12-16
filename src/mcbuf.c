#include <string.h>
#include "mcbuf.h"

// ---------------- writer ----------------
void wb_init(wbuf_t *w, uint8_t *mem, int cap) {
    w->data = mem; w->len = 0; w->cap = cap; w->overflow = false;
}

void wb_bytes(wbuf_t *w, const void *src, int n) {
    if (w->len + n > w->cap) { w->overflow = true; return; }
    memcpy(w->data + w->len, src, (size_t)n);
    w->len += n;
}

void wb_u8(wbuf_t *w, uint8_t v) {
    if (w->len + 1 > w->cap) { w->overflow = true; return; }
    w->data[w->len++] = v;
}

void wb_u16(wbuf_t *w, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v >> 8), (uint8_t)v };
    wb_bytes(w, b, 2);
}

void wb_i32(wbuf_t *w, int32_t v) {
    uint32_t u = (uint32_t)v;
    uint8_t b[4] = { (uint8_t)(u >> 24), (uint8_t)(u >> 16), (uint8_t)(u >> 8), (uint8_t)u };
    wb_bytes(w, b, 4);
}

void wb_i64(wbuf_t *w, int64_t v) {
    wb_i32(w, (int32_t)((uint64_t)v >> 32));
    wb_i32(w, (int32_t)(uint32_t)v);
}

void wb_f32(wbuf_t *w, float v) {
    uint32_t u; memcpy(&u, &v, 4);
    wb_i32(w, (int32_t)u);
}

void wb_f64(wbuf_t *w, double v) {
    uint64_t u; memcpy(&u, &v, 8);
    wb_i64(w, (int64_t)u);
}

int varint_size(int32_t v) {
    uint32_t u = (uint32_t)v;
    int n = 1;
    while (u >= 0x80) { u >>= 7; n++; }
    return n;
}

int varint_put(uint8_t *dst, int32_t v) {
    uint32_t u = (uint32_t)v;
    int n = 0;
    while (u >= 0x80) { dst[n++] = (uint8_t)(u | 0x80); u >>= 7; }
    dst[n++] = (uint8_t)u;
    return n;
}

void wb_varint(wbuf_t *w, int32_t v) {
    uint8_t b[5];
    wb_bytes(w, b, varint_put(b, v));
}

void wb_string(wbuf_t *w, const char *s) {
    int n = (int)strlen(s);
    wb_varint(w, n);
    wb_bytes(w, s, n);
}

void wb_position(wbuf_t *w, int32_t x, int32_t y, int32_t z) {
    uint64_t v = ((uint64_t)(x & 0x3FFFFFF) << 38) |
                 ((uint64_t)(z & 0x3FFFFFF) << 12) |
                 (uint64_t)(y & 0xFFF);
    wb_i64(w, (int64_t)v);
}

void wb_text(wbuf_t *w, const char *s) {
    // Network NBT: a root string tag (type 8, no name) is a valid text component.
    int n = (int)strlen(s);
    wb_u8(w, 8);
    wb_u16(w, (uint16_t)n);
    wb_bytes(w, s, n);
}

// ---------------- reader ----------------
void rb_init(rbuf_t *r, const uint8_t *p, int len) {
    r->p = p; r->len = len; r->pos = 0; r->err = false;
}

static inline bool rb_need(rbuf_t *r, int n) {
    if (r->err || r->pos + n > r->len) { r->err = true; return false; }
    return true;
}

uint8_t rb_u8(rbuf_t *r) {
    if (!rb_need(r, 1)) return 0;
    return r->p[r->pos++];
}

uint16_t rb_u16(rbuf_t *r) {
    if (!rb_need(r, 2)) return 0;
    uint16_t v = (uint16_t)((r->p[r->pos] << 8) | r->p[r->pos + 1]);
    r->pos += 2;
    return v;
}

int32_t rb_i32(rbuf_t *r) {
    if (!rb_need(r, 4)) return 0;
    const uint8_t *b = r->p + r->pos;
    r->pos += 4;
    return (int32_t)(((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3]);
}

int64_t rb_i64(rbuf_t *r) {
    uint64_t hi = (uint32_t)rb_i32(r);
    uint64_t lo = (uint32_t)rb_i32(r);
    return (int64_t)((hi << 32) | lo);
}

float rb_f32(rbuf_t *r) {
    uint32_t u = (uint32_t)rb_i32(r);
    float f; memcpy(&f, &u, 4);
    return f;
}

double rb_f64(rbuf_t *r) {
    uint64_t u = (uint64_t)rb_i64(r);
    double d; memcpy(&d, &u, 8);
    return d;
}

int varint_try_decode(const uint8_t *p, int len, int32_t *out) {
    uint32_t v = 0;
    for (int i = 0; i < 5; i++) {
        if (i >= len) return 0;
        v |= (uint32_t)(p[i] & 0x7F) << (7 * i);
        if (!(p[i] & 0x80)) { *out = (int32_t)v; return i + 1; }
    }
    return -1;
}

int32_t rb_varint(rbuf_t *r) {
    if (r->err) return 0;
    int32_t v = 0;
    int n = varint_try_decode(r->p + r->pos, r->len - r->pos, &v);
    if (n <= 0) { r->err = true; return 0; }
    r->pos += n;
    return v;
}

int rb_string(rbuf_t *r, char *out, int max) {
    int32_t n = rb_varint(r);
    if (n < 0 || !rb_need(r, n)) { if (max > 0) out[0] = 0; return 0; }
    int c = n < max - 1 ? n : max - 1;
    memcpy(out, r->p + r->pos, (size_t)c);
    out[c] = 0;
    r->pos += n;
    return c;
}

void rb_bytes(rbuf_t *r, void *out, int n) {
    if (!rb_need(r, n)) { memset(out, 0, (size_t)n); return; }
    memcpy(out, r->p + r->pos, (size_t)n);
    r->pos += n;
}

void rb_skip(rbuf_t *r, int n) {
    if (rb_need(r, n)) r->pos += n;
}

void rb_position(rbuf_t *r, int32_t *x, int32_t *y, int32_t *z) {
    uint64_t v = (uint64_t)rb_i64(r);
    int32_t px = (int32_t)(v >> 38);
    int32_t pz = (int32_t)((v >> 12) & 0x3FFFFFF);
    int32_t py = (int32_t)(v & 0xFFF);
    if (px >= (1 << 25)) px -= (1 << 26);
    if (pz >= (1 << 25)) pz -= (1 << 26);
    if (py >= (1 << 11)) py -= (1 << 12);
    *x = px; *y = py; *z = pz;
}
