#pragma once
// Save/load the world (seed + block edits). Pico: last 64 KB of flash. PC: world.bin.
#include <stdint.h>
#include <stdbool.h>

// Image layout shared by both backends.
typedef struct {
    uint32_t magic;      // 'BSKY'
    uint16_t version;
    uint16_t count;      // number of block_change_t entries following
    uint32_t seed;
    uint32_t crc;        // CRC-32 of the entries
} persist_hdr_t;

#define PERSIST_MAGIC   0x594B5342u
#define PERSIST_VERSION 1

bool persist_load(void);          // fills g_changes if a valid image matching the seed exists
void persist_mark_dirty(void);
void persist_poll(uint32_t now);  // saves after edits settle (debounced)
bool persist_save(void);

uint32_t persist_crc32(const void *data, uint32_t len);
// Backend: write/read a complete image (header + entries).
bool persist_backend_write(const persist_hdr_t *h, const void *entries, uint32_t len);
bool persist_backend_read(persist_hdr_t *h, void *entries, uint32_t max_len);
