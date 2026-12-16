#pragma once
// Minecraft wire-format readers and writers (big-endian, VarInt, strings).
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// ---- writer ----
typedef struct {
    uint8_t *data;
    int      len;
    int      cap;
    bool     overflow;   // set if any write didn't fit; packet must be dropped
} wbuf_t;

void wb_init(wbuf_t *w, uint8_t *mem, int cap);
void wb_bytes(wbuf_t *w, const void *src, int n);
void wb_u8(wbuf_t *w, uint8_t v);
static inline void wb_bool(wbuf_t *w, bool v) { wb_u8(w, v ? 1 : 0); }
void wb_u16(wbuf_t *w, uint16_t v);
void wb_i32(wbuf_t *w, int32_t v);
void wb_i64(wbuf_t *w, int64_t v);
void wb_f32(wbuf_t *w, float v);
void wb_f64(wbuf_t *w, double v);
void wb_varint(wbuf_t *w, int32_t v);
void wb_string(wbuf_t *w, const char *s);
void wb_position(wbuf_t *w, int32_t x, int32_t y, int32_t z);
// Text component as network NBT: {"text": s} encoded as a bare string tag.
void wb_text_n(wbuf_t *w, const char *s, int n);  // includes embedded NULs
void wb_text(wbuf_t *w, const char *s);

int  varint_size(int32_t v);
int  varint_put(uint8_t *dst, int32_t v);   // returns bytes written (1..5)

// ---- reader ----
typedef struct {
    const uint8_t *p;
    int  len;
    int  pos;
    bool err;            // set on any read past the end / malformed data
} rbuf_t;

void     rb_init(rbuf_t *r, const uint8_t *p, int len);
uint8_t  rb_u8(rbuf_t *r);
static inline bool rb_bool(rbuf_t *r) { return rb_u8(r) != 0; }
uint16_t rb_u16(rbuf_t *r);
int32_t  rb_i32(rbuf_t *r);
int64_t  rb_i64(rbuf_t *r);
float    rb_f32(rbuf_t *r);
double   rb_f64(rbuf_t *r);
int32_t  rb_varint(rbuf_t *r);
int      rb_string_limit(rbuf_t *r, char *out, int cap, int utf16_units);
int      rb_string(rbuf_t *r, char *out, int max);  // NUL-terminated, truncates
void     rb_bytes(rbuf_t *r, void *out, int n);
void     rb_skip(rbuf_t *r, int n);
void     rb_position(rbuf_t *r, int32_t *x, int32_t *y, int32_t *z);

// Decode a VarInt from raw bytes. Returns bytes consumed, 0 if incomplete, -1 if malformed.
int varint_try_decode(const uint8_t *p, int len, int32_t *out);
