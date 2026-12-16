#pragma once
// Player edits, bucketed by chunk.
//   directory: sorted (cx, cz) -> start index into the record array
//   record:    uint32 = local key (y<<8 | lz<<4 | lx) << 16 | block state
// Records of one chunk are contiguous and sorted by local key (so by y), which gives
// O(log n) point lookups, a free per-chunk range for chunk sends, and 4 bytes per edit.
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct { int8_t cx, cz; uint16_t start; } edit_chunk_t;

extern edit_chunk_t g_edit_dir[EDIT_MAX_CHUNKS];
extern uint32_t     g_edit_rec[EDIT_MAX_RECORDS];
extern int          g_edit_dir_n, g_edit_rec_n;

#define EDIT_REC(lx, y, lz, state) \
    (((uint32_t)(((y) << 8) | ((lz) << 4) | (lx)) << 16) | (uint16_t)(state))
#define EDIT_REC_Y(r)     ((int)((r) >> 24))
#define EDIT_REC_LZ(r)    ((int)(((r) >> 20) & 15))
#define EDIT_REC_LX(r)    ((int)(((r) >> 16) & 15))
#define EDIT_REC_STATE(r) ((uint16_t)(r))

void edits_clear(void);
static inline int edits_count(void) { return g_edit_rec_n; }
// True if (x, z) can be stored (chunk coords fit int8: |x|,|z| < 2048) and 0 <= y < 256.
bool edits_in_range(int32_t x, int32_t y, int32_t z);
// Edited state at a position, or -1 if unedited.
int  edits_get(int32_t x, int32_t y, int32_t z);
// Insert or replace. False if out of range or full.
bool edits_put(int32_t x, int32_t y, int32_t z, uint16_t state);
// Remove if present.
void edits_remove(int32_t x, int32_t y, int32_t z);
// Records of one chunk (sorted by y); returns count.
int  edits_chunk(int32_t cx, int32_t cz, const uint32_t **recs);
// Structural self-check (sortedness, ranges). Used by tests and after loading a save.
bool edits_valid(void);
