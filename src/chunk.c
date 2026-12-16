// Chunk Data and Update Light (0x27) serializer.
// Streams the packet straight to the transport in two passes (size, then bytes),
// so RAM use is one 8 KB section buffer regardless of chunk contents.
#include <string.h>
#include "chunk.h"
#include "world.h"
#include "mcbuf.h"
#include "net.h"
#include "gen_data.h"
#include "deflate.h"
#include "config.h"

#define PKT_CHUNK_DATA 0x27

chunk_stats_t g_chunk_stats;
int g_light_mode = 1;   // no light data: with ambient_light 1.0 the client renders full-bright (verify with a fresh join)
static chunkgen_t s_gen;
static uint16_t   s_sec[4096];
static uint16_t   s_pal[256];
static uint16_t   s_heights[256];

typedef struct {
    uint16_t count;     // non-air blocks
    uint8_t  bpe;       // 0 = single value, 4..8 = indirect, MC_DIRECT_BPE = direct
    uint16_t pal_len;
    int      size;      // serialized size in bytes
    int      cache_off; // offset in s_cache, or -1 if not cached
} secmeta_t;
static secmeta_t s_meta[WORLD_SECTIONS];

// ---------------- staged output ----------------
// Either streams to a connection through a small staging buffer, or (mem) writes into
// a fixed memory region and reports overflow through ok=false.
typedef struct { int conn; uint8_t *buf; int n, cap; bool ok, mem; deflate_t *z; } out_t;

// Serialized sections from pass 1, so pass 2 doesn't regenerate them.
#define SECTION_CACHE_BYTES 16384
static uint8_t s_stage[512];
static uint8_t s_cache[SECTION_CACHE_BYTES];

// Compressed chunk output; chunks that don't fit are sent uncompressed.
static deflate_t s_defl;
static uint8_t   s_comp[8192];

static void out_flush(out_t *o) {
    if (o->mem) return;
    if (o->n && o->ok) o->ok = net_send(o->conn, o->buf, o->n);
    o->n = 0;
}
static void out_bytes(out_t *o, const void *src, int len) {
    const uint8_t *p = (const uint8_t *)src;
    if (o->z) { defl_write(o->z, p, len); return; }
    if (o->mem) {
        if (!o->ok || o->n + len > o->cap) { o->ok = false; return; }
        memcpy(o->buf + o->n, p, (size_t)len);
        o->n += len;
        return;
    }
    while (len > 0) {
        int c = o->cap - o->n;
        if (c > len) c = len;
        memcpy(o->buf + o->n, p, (size_t)c);
        o->n += c; p += c; len -= c;
        if (o->n == o->cap) out_flush(o);
    }
}
static void out_u8(out_t *o, uint8_t v) { out_bytes(o, &v, 1); }
static void out_varint(out_t *o, int32_t v) { uint8_t b[5]; out_bytes(o, b, varint_put(b, v)); }
static void out_i32(out_t *o, int32_t v) {
    uint8_t b[4] = { (uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v };
    out_bytes(o, b, 4);
}
static void out_u64(out_t *o, uint64_t v) {
    uint8_t b[8];
    for (int i = 0; i < 8; i++) b[i] = (uint8_t)(v >> (56 - 8 * i));
    out_bytes(o, b, 8);
}

// ---------------- palette helpers ----------------
static int build_palette(const uint16_t *sec, uint16_t *pal, uint16_t *nonair) {
    int n = 0;
    uint16_t cnt = 0;
    uint16_t last = 0xFFFF;
    bool full = false;
    for (int i = 0; i < 4096; i++) {
        uint16_t b = sec[i];
        if (b) cnt++;
        if (b == last || full) continue;
        last = b;
        int j = 0;
        while (j < n && pal[j] != b) j++;
        if (j == n) {
            if (n == 256) { full = true; n = 257; continue; }
            pal[n++] = b;
        }
    }
    *nonair = cnt;
    return n;
}

static int bits_for(int n) { int b = 0; while ((1 << b) < n) b++; return b; }

static int longs_for(int bpe) { int epl = 64 / bpe; return (4096 + epl - 1) / epl; }

static void meta_for(secmeta_t *m, int pal_len, uint16_t count, const uint16_t *pal, uint8_t biome) {
    m->count = count;
    m->pal_len = (uint16_t)pal_len;
    int sz = 2 + 1;
    if (pal_len <= 1) {
        m->bpe = 0;
        sz += varint_size(pal_len ? pal[0] : 0);
    } else if (pal_len <= 256) {
        int b = bits_for(pal_len);
        m->bpe = (uint8_t)(b < 4 ? 4 : b);
        sz += varint_size(pal_len);
        for (int i = 0; i < pal_len; i++) sz += varint_size(pal[i]);
        sz += longs_for(m->bpe) * 8;
    } else {
        m->bpe = MC_DIRECT_BPE;
        sz += longs_for(m->bpe) * 8;
    }
    sz += 1 + varint_size(biome);   // biomes: single-valued container
    m->size = sz;
}

static inline int pal_index(const uint16_t *pal, int n, uint16_t b) {
    for (int j = 0; j < n; j++) if (pal[j] == b) return j;
    return 0;
}

static void write_section(out_t *o, const secmeta_t *m, const uint16_t *sec, const uint16_t *pal, uint8_t biome) {
    uint8_t b2[2] = { (uint8_t)(m->count >> 8), (uint8_t)m->count };
    out_bytes(o, b2, 2);
    out_u8(o, m->bpe);
    if (m->bpe == 0) {
        out_varint(o, m->pal_len ? pal[0] : 0);
    } else {
        bool direct = m->bpe == MC_DIRECT_BPE;
        if (!direct) {
            out_varint(o, m->pal_len);
            for (int i = 0; i < m->pal_len; i++) out_varint(o, pal[i]);
        }
        int bpe = m->bpe, epl = 64 / bpe, nl = longs_for(bpe);
        uint16_t last_b = 0xFFFF; int last_i = 0;
        for (int L = 0; L < nl; L++) {
            uint64_t v = 0;
            for (int j = 0; j < epl; j++) {
                int idx = L * epl + j;
                if (idx >= 4096) break;
                uint16_t b = sec[idx];
                uint32_t e;
                if (direct) e = b;
                else {
                    if (b != last_b) { last_b = b; last_i = pal_index(pal, m->pal_len, b); }
                    e = (uint32_t)last_i;
                }
                v |= (uint64_t)e << (j * bpe);
            }
            out_u64(o, v);
        }
    }
    out_u8(o, 0);           // biomes: bits per entry 0 (single value)
    out_varint(o, biome);
}

// ---------------- packet ----------------
#define HM_BPE   9                          // bits for heights 0..256
#define HM_EPL   (64 / HM_BPE)
#define HM_LONGS ((256 + HM_EPL - 1) / HM_EPL)

static int heightmaps_size(void) {
    return 1 + 2 * (1 + varint_size(HM_LONGS) + HM_LONGS * 8);
}
static void write_heightmaps(out_t *o) {
    static const uint8_t types[2] = { 1, 4 };   // WORLD_SURFACE, MOTION_BLOCKING
    out_varint(o, 2);
    for (int t = 0; t < 2; t++) {
        out_varint(o, types[t]);
        out_varint(o, HM_LONGS);
        for (int L = 0; L < HM_LONGS; L++) {
            uint64_t v = 0;
            for (int j = 0; j < HM_EPL; j++) {
                int idx = L * HM_EPL + j;
                if (idx >= 256) break;
                v |= (uint64_t)s_heights[idx] << (j * HM_BPE);
            }
            out_u64(o, v);
        }
    }
}

// Everything after the packet length: id, header, sections, light.
static void emit_body(out_t *o, chunkgen_t *g, int32_t cx, int32_t cz, int data_size,
                      uint32_t sky_mask, int sky_count) {
    out_varint(o, PKT_CHUNK_DATA);
    out_i32(o, cx);
    out_i32(o, cz);
    write_heightmaps(o);
    out_varint(o, data_size);
    for (int sy = 0; sy < WORLD_SECTIONS && o->ok; sy++) {
        secmeta_t *m = &s_meta[sy];
        if (m->count == 0) {            // all air: single-value container
            uint16_t air = 0;
            write_section(o, m, &air, &air, g->chunk_biome);
            continue;
        }
        if (m->cache_off >= 0) { out_bytes(o, s_cache + m->cache_off, m->size); continue; }
        uint16_t cnt;                   // not cached: regenerate
        chunkgen_fill_section(g, sy, s_sec);
        build_palette(s_sec, s_pal, &cnt);
        write_section(o, m, s_sec, s_pal, g->chunk_biome);
    }
    out_varint(o, 0);                   // block entities
    if (sky_mask) { out_varint(o, 1); out_u64(o, sky_mask); } else out_varint(o, 0);
    out_varint(o, 0);                   // block light mask
    out_varint(o, 0);                   // empty sky light mask
    out_varint(o, 0);                   // empty block light mask
    out_varint(o, sky_count);
    static const uint8_t full[64] = {
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF };
    for (int i = 0; i < sky_count && o->ok; i++) {
        out_varint(o, 2048);
        for (int k = 0; k < 2048 / 64; k++) out_bytes(o, full, 64);
    }
    out_varint(o, 0);                   // block light arrays
}

bool chunk_send(int conn, int32_t cx, int32_t cz, bool compress) {
    uint32_t t0 = net_micros();
    chunkgen_t *g = &s_gen;
    chunkgen_prepare(g, cx, cz);
    memset(s_heights, 0, sizeof(s_heights));

    // Pass 1: sizes, palettes, heightmap, light range.
    int data_size = 0;
    int lo = -1, hi = -1;
    int cache_used = 0;
    for (int sy = 0; sy < WORLD_SECTIONS; sy++) {
        secmeta_t *m = &s_meta[sy];
        if (!chunkgen_section_maybe_nonempty(g, sy)) {
            uint16_t air = 0;
            meta_for(m, 1, 0, &air, g->chunk_biome);
        } else {
            chunkgen_fill_section(g, sy, s_sec);
            uint16_t count;
            int n = build_palette(s_sec, s_pal, &count);
            meta_for(m, n, count, s_pal, g->chunk_biome);
            m->cache_off = -1;
            if (count) {
                out_t mo = { -1, s_cache + cache_used, 0, SECTION_CACHE_BYTES - cache_used, true, true, NULL };
                write_section(&mo, m, s_sec, s_pal, g->chunk_biome);
                if (mo.ok) { m->cache_off = cache_used; cache_used += mo.n; }
                if (lo < 0) lo = sy;
                hi = sy;
                for (int ly = 15; ly >= 0; ly--) {
                    const uint16_t *row = &s_sec[ly * 256];
                    uint16_t h = (uint16_t)(sy * 16 + ly + 1);
                    for (int i = 0; i < 256; i++)
                        if (row[i] && s_heights[i] < h) s_heights[i] = h;
                }
            }
        }
        data_size += m->size;
    }

    // Sky light: full-bright arrays for light sections spanning the content (+1 above).
    // Sections outside are left unsent; the client treats them as open sky (15).
    uint32_t sky_mask = 0;
    int sky_count = 0;
    if (lo >= 0 && g_light_mode == 0) {
        int top = hi + 2 < WORLD_SECTIONS + 1 ? hi + 2 : WORLD_SECTIONS + 1;  // light index
        for (int li = lo + 1; li <= top; li++) { sky_mask |= 1u << li; sky_count++; }
    }

    int light_size = (sky_mask ? 1 + 8 : 1)          // sky mask
                   + 1 + 1 + 1                        // block mask, empty sky, empty block
                   + varint_size(sky_count) + sky_count * (2 + 2048)
                   + 1;                               // block light arrays: 0
    int body = 1 /*packet id*/ + 4 + 4 + heightmaps_size()
             + varint_size(data_size) + data_size
             + 1 /*block entities*/ + light_size;

    uint32_t t1 = net_micros();
    uint32_t wire = 0;
    bool ok = true;
    if (compress && body >= COMPRESS_THRESHOLD) {
        out_t zo = { .ok = true, .z = &s_defl };
        defl_begin(&s_defl, s_comp, (int)sizeof(s_comp));
        emit_body(&zo, g, cx, cz, data_size, sky_mask, sky_count);
        int clen = defl_end(&s_defl);
        if (clen > 0) {
            out_t o = { conn, s_stage, 0, (int)sizeof(s_stage), true, false, NULL };
            out_varint(&o, varint_size(body) + clen);
            out_varint(&o, body);                 // uncompressed length
            out_bytes(&o, s_comp, clen);
            out_flush(&o);
            ok = o.ok;
            wire = (uint32_t)(varint_size(varint_size(body) + clen) + varint_size(body) + clen);
            goto done;
        }
    }
    {
        out_t o = { conn, s_stage, 0, (int)sizeof(s_stage), true, false, NULL };
        if (compress) { out_varint(&o, body + 1); out_u8(&o, 0); }   // "not compressed" marker
        else out_varint(&o, body);
        emit_body(&o, g, cx, cz, data_size, sky_mask, sky_count);
        out_flush(&o);
        ok = o.ok;
        wire = (uint32_t)(body + varint_size(body) + (compress ? 1 : 0));
    }
done:;
    uint32_t t2 = net_micros();
    g_chunk_stats.chunks++;
    g_chunk_stats.gen_us += t1 - t0;
    g_chunk_stats.total_us += t2 - t0;
    g_chunk_stats.bytes += wire;
    return ok;
}
