#pragma once
// Floating-island world: generated on demand from a seed, plus a list of player edits.
// Nothing is cached per chunk — a chunk is regenerated each time it is sent.
// All generation math is integer / fixed-point (RP2040 has no FPU).
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct {
    int16_t x, z;        // centre (block coords)
    int16_t top;         // surface height at centre
    uint8_t r;           // base radius
    uint8_t depth;       // underside depth at centre
    uint8_t biome;       // network biome id (BIOME_*)
} island_t;

typedef struct {
    uint32_t seed;
    uint8_t  island_count;
    island_t islands[ISLAND_COUNT];
    int32_t  spawn_x, spawn_y, spawn_z;
} world_t;

extern world_t g_world;

void world_init(uint32_t seed);

// ---- player edits ----
typedef struct { int16_t x, y, z; uint16_t state; } block_change_t;
extern block_change_t g_changes[MAX_BLOCK_CHANGES];
extern int            g_change_count;

// Record an edit. Returns false if the change table is full.
bool world_set_block(int32_t x, int32_t y, int32_t z, uint16_t state);
// Current block state at a position (generation + edits). Moderately expensive.
uint16_t world_get_block(int32_t x, int32_t y, int32_t z);

// ---- chunk generation ----
#define CG_MAX_TREES   24
#define CG_MAX_EDITS   256

typedef struct {
    int8_t  lx, lz;      // trunk position relative to chunk origin (may be outside 0..15)
    int16_t y;           // first trunk block
    uint8_t type;        // TREE_*
    uint8_t height;      // trunk height
    uint8_t var;         // shape variation bits
} tree_t;

typedef struct {
    int32_t  cx, cz;
    int16_t  top[256];   // surface block y per column (index lz*16+lx); -1 if no island
    int16_t  bot[256];   // lowest block y
    uint8_t  biome[256];
    uint8_t  edge[256];  // 0 at island centre .. 255 at the rim
    uint8_t  chunk_biome;
    int16_t  min_y, max_y;   // vertical extent of anything in this chunk (incl. trees, edits)
    uint8_t  tree_count;
    tree_t   trees[CG_MAX_TREES];
    uint16_t edit_count;
    uint16_t edits[CG_MAX_EDITS]; // indices into g_changes
} chunkgen_t;

// Prepare column/feature data for one chunk.
void chunkgen_prepare(chunkgen_t *g, int32_t cx, int32_t cz);
// True if section sy (0..WORLD_SECTIONS-1) may contain non-air blocks.
bool chunkgen_section_maybe_nonempty(const chunkgen_t *g, int sy);
// Fill a 16x16x16 section (index = (y*16 + z)*16 + x) with block states.
void chunkgen_fill_section(const chunkgen_t *g, int sy, uint16_t *out);
