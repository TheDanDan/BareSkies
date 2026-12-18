#pragma once
// Floating-island world: generated on demand from a seed, plus a list of player edits.
// Nothing is cached per chunk — a chunk is regenerated each time it is sent.
// All generation math is integer / fixed-point (RP2040 has no FPU).
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "gen_data.h"

// Bump whenever generation changes: saves made by another version are discarded.
#define WORLDGEN_VERSION 6
#define ISLAND_LANDING_RISE 4 // level 3x3 centre above the surface base

// A compact archipelago: every island extent lies within this Chebyshev radius of spawn.
#define WORLD_RADIUS        240
#define ISLANDS_MIN         8     // islands per world (g_world.island_count)
#define ISLANDS_MAX         11
_Static_assert(ISLANDS_MAX <= ISLAND_COUNT, "island table too small");

enum { RIDGE, MESA, PLATEAU, SPIRES, CRESCENT, SHAPE_COUNT };
#define MAX_LOBES 7
#define GROTTO_SHAFT_X 3   // v3 server compatibility only

// Signature resource of each island type (index: biome id), placed only on islands of
// that type: at the tips of hanging spires and the keel, on cavern ceilings, in veins
// or (World Tree) in the crown. Story and recipe code can key progression on these.
extern const uint16_t ISLAND_SIGNATURE[MC_BIOME_COUNT];
// Island types on the story path get a walkable outcrop of this block.
#define OUTCROP_BIOMES ((1u << BIOME_CLOUD_SEA) | (1u << BIOME_EMBER_ISLE) | (1u << BIOME_WORLD_TREE) | \
                        (1u << BIOME_SKY_RUINS) | (1u << BIOME_BADLANDS) | (1u << BIOME_CRYSTAL_GROVE))
#define OUTCROP_BLOCK(biome) ((biome) == BIOME_CRYSTAL_GROVE ? B_AMETHYST : ISLAND_SIGNATURE[biome])

typedef struct {
    int8_t dx, dz;
    uint8_t radius;
    uint16_t inv_r2;     // ceil(2^19 / radius^2), minimum radius 4
} lobe_t;

typedef struct {
    int16_t x, z;        // centre (block coords)
    int16_t top;         // section-aligned surface base
    uint8_t r, reach;    // core radius and conservative horizontal extent
    uint8_t depth;       // nominal keel depth below the surface base
    uint8_t biome;       // network biome id (BIOME_*)
    uint8_t parent;      // visible neighbour toward home (0 for home)
    uint8_t lobe_count;
    uint8_t shape;
    lobe_t lobes[MAX_LOBES];
    int8_t peak_x, peak_z; // underside cavern centre relative to the landing
    uint8_t spire;         // v3 server compatibility, always zero
    uint8_t cavern;        // cavern radius, 0 if none
    int8_t lake_x, lake_z; // enclosed lake or pond centre relative to the landing
    uint8_t lake_r;        // 0 if none
    int8_t crop_x, crop_z; // signature outcrop (3 surface blocks) relative to the landing, 0 0 if none
} island_t;

typedef struct {
    uint32_t seed;
    uint8_t  island_count;
    island_t islands[ISLAND_COUNT];
    uint8_t phase[ISLAND_COUNT]; // 0 overworld, 1 Nether
    int32_t  spawn_x, spawn_y, spawn_z;
    uint8_t  strata[WORLD_HEIGHT + 8]; // rock band per level: random runs of 2..6 blocks
} world_t;

extern world_t g_world;

void world_init(uint32_t seed);
#ifdef PLATFORM_PC
void world_init_fallback(uint32_t seed); // exercise the recovery layout in host tests
#endif

// ---- player edits (stored in edits.c) ----

// Record an edit. Returns false if the change table is full.
bool world_set_block(int32_t x, int32_t y, int32_t z, uint16_t state);
// Current block state at a position (generation + edits). Moderately expensive.
uint16_t world_get_block(int32_t x, int32_t y, int32_t z);
// Natural surface, before decoration and edits. -1 means open sky.
int world_surface_y(int x, int z);

// Eight generated cells starting at y, without layers or edits. Returns the
// island index (-1 for empty sky) and the generated surface elevation.
int world_probe_column(int x, int y, int z, uint16_t cells[8], int *top);

// ---- chunk generation ----
#define CG_MAX_TREES   17

typedef struct {
    int8_t  lx, lz;      // trunk position relative to chunk origin (may be outside 0..15)
    int16_t y;           // first trunk block
    uint8_t type;        // TREE_*
    uint8_t height;      // trunk height
    uint8_t biome;
} tree_t;

typedef struct {
    int32_t  cx, cz;
    int16_t  top[256];   // surface block y per column (index lz*16+lx); -1 if no island
    int16_t  bot[256];   // lowest block y
    uint8_t  biome[256];
    uint8_t  surface[256]; // phase-dependent material region
    uint8_t  base[256];  // reference level for caves
    uint8_t  water[256]; // pond depth
    uint8_t  edge[256];  // 0 at island centre .. 255 at the rim
    uint8_t  patch[256], warp[256], tex[256]; // smooth texture fields, 0..63
    uint8_t  lo1[256], hi1[256], lo2[256], hi2[256]; // carved air (absolute y, empty if lo > hi)
    uint8_t  hang[256];  // hanging length, keel/spire tip, cavern ceiling, hash nibble
    uint8_t  chunk_biome;
    int16_t  min_y, max_y;   // vertical extent of anything in this chunk (incl. trees, edits)
    uint8_t  tree_count;
    tree_t   trees[CG_MAX_TREES];
    uint16_t edit_count;
    const uint32_t *edits;   // this chunk's edit records (edits.h), sorted by y
} chunkgen_t;

// Prepare column/feature data for one chunk.
void chunkgen_prepare(chunkgen_t *g, int32_t cx, int32_t cz);
// True if section sy (0..WORLD_SECTIONS-1) may contain non-air blocks.
bool chunkgen_section_maybe_nonempty(const chunkgen_t *g, int sy);
// Fill a 16x16x16 section (index = (y*16 + z)*16 + x) with block states.
void chunkgen_fill_section(const chunkgen_t *g, int sy, uint16_t *out);

// Protected overlays override edits. Return -1 for no override. Optional
// section callbacks receive out == NULL for a cheap intersection test.
typedef struct {
    int (*block)(int x,int y,int z);
    bool (*section)(int cx,int sy,int cz,uint16_t *out);
} world_layer_t;
enum { LAYER_STORY, LAYER_WICK, LAYER_COUNT };
extern world_layer_t world_layers[LAYER_COUNT];
