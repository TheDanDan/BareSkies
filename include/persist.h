#pragma once
// World save: seed + edit store (edits.h). Pico: A/B slots in the last 64 KB of flash,
// so an interrupted save always leaves the previous image intact. PC: world.bin (atomic rename).
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct {
    uint32_t magic;      // 'BSKY'
    uint16_t version;
    uint16_t dir_n;      // edit directory entries
    uint16_t rec_n;      // edit records
    uint16_t gen_ver;    // world generator version (old saves are dropped when it changes)
    uint32_t seed;
    uint32_t serial;     // increments every save; newest valid slot wins
    uint8_t phase[ISLAND_COUNT];
    uint8_t reserved[3];
    uint32_t crc;        // header preceding crc, then directory and records
} persist_hdr_t;

#define PERSIST_MAGIC   0x594B5342u
#define PERSIST_VERSION 3

// Newest compatible save of ANY seed: returns its seed and island phases (edits go to edits.h).
bool persist_load(uint32_t *seed_out, uint8_t *phase_out);
void persist_mark_dirty(void);
void persist_poll(uint32_t now);  // saves after edits settle (debounced)
bool persist_read_only(void);
bool persist_save(void);
uint32_t persist_header_crc(const persist_hdr_t *h);
bool persist_compatible(const persist_hdr_t *h);

uint32_t persist_crc32(uint32_t crc, const void *data, uint32_t len);  // start with 0
// Backend. Payload is two segments (directory, records).
bool persist_backend_write(const persist_hdr_t *h, const void *a, uint32_t na, const void *b, uint32_t nb);
// Newest image whose header and CRC are valid; copies the payload. False if none.
bool persist_backend_read(persist_hdr_t *h, void *a, uint32_t max_a, void *b, uint32_t max_b);
