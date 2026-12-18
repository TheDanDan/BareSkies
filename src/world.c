#include <string.h>
#include "world.h"
#include "edits.h"

world_t        g_world;

enum { TREE_OAK, TREE_BIRCH, TREE_CHERRY, TREE_RED_CAP, TREE_BROWN_CAP, TREE_ICE,
       TREE_CRIMSON, TREE_WARPED, TREE_PALM, TREE_CRYSTAL, TREE_ANCIENT, TREE_ARCH,
       TREE_PILLAR, TREE_CLOUD, TREE_BOULDER, TREE_BUSH, TREE_LOG, TREE_CIRCLE, TREE_NONE };

// Salts so different features don't correlate.
#define SALT_NETHER 0x90153D24u
#define SALT_EDGE   0x1F3D5B79u
#define SALT_SPINE  0x2C4E6A8Cu
#define SALT_JAG    0x3B5D7F91u
#define SALT_ORE    0x4A6C8EA0u
#define SALT_DECOR  0x5B7D9FB1u
#define SALT_TREE   0x6C8EA0C2u
#define SALT_LEAF   0x7D9FB1D3u
#define SALT_DRIP   0x8EA0C2E4u
#define SALT_CAVE   0x9FB1D3F5u
#define SALT_HILL   0xA0C2E406u

// ---------------- hashing & noise (integer only) ----------------
static inline uint32_t mix32(uint32_t h) {
    h ^= h >> 16; h *= 0x7FEB352Du;
    h ^= h >> 15; h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}
static inline uint32_t hash2(uint32_t s, int32_t x, int32_t z) {
    return mix32(s ^ mix32((uint32_t)x * 0x9E3779B1u ^ mix32((uint32_t)z + 0x632BE5ABu)));
}
static inline uint32_t hash3(uint32_t s, int32_t x, int32_t y, int32_t z) {
    return mix32(hash2(s, x, z) ^ ((uint32_t)y * 0x85EBCA77u));
}

// 2D value noise, result 0..255. Cell size = 1 << shift.
static int vnoise(uint32_t s, int32_t x, int32_t z, int shift) {
    int32_t gx = x >> shift, gz = z >> shift;           // arithmetic shift == floor
    int32_t mask = (1 << shift) - 1;
    int tx = (int)(((x & mask) << 8) >> shift);         // 0..255
    int tz = (int)(((z & mask) << 8) >> shift);
    tx = (tx * tx * (768 - 2 * tx)) >> 16;              // smoothstep
    tz = (tz * tz * (768 - 2 * tz)) >> 16;
    int v00 = (int)(hash2(s, gx,     gz)     & 255);
    int v10 = (int)(hash2(s, gx + 1, gz)     & 255);
    int v01 = (int)(hash2(s, gx,     gz + 1) & 255);
    int v11 = (int)(hash2(s, gx + 1, gz + 1) & 255);
    int a = v00 + (((v10 - v00) * tx) >> 8);
    int b = v01 + (((v11 - v01) * tx) >> 8);
    return a + (((b - a) * tz) >> 8);
}

static inline int iabs(int v) { return v < 0 ? -v : v; }
static inline int sq(int v) { return v * v; }
static inline int max(int a, int b) { return a > b ? a : b; }
static inline int min(int a, int b) { return a < b ? a : b; }

// ---------------- island styles ----------------
// One row per island type keeps materials, depth and features out of the code paths.
enum { M_BOULDER = 1, M_BUSH = 2, M_LOG = 4, M_CIRCLE = 8 };
typedef struct {
    uint16_t top, alt1, alt2, path, soil;  // ground cover: main, two patch kinds, paths
    uint16_t rock[4];       // strata classes (half, quarter, eighth, eighth)
    uint16_t deep, under;   // lowest part of the keel and its skin
    uint16_t blob, special; // blob patches; rare vein (or the signature)
    uint16_t hang_body, hang_tip, mount; // hanging strands (tip: on spire tips and 1 in 16) and cavern lining
    uint16_t leaf, plant[3];
    uint8_t depth, depth_span; // keel depth range
    uint8_t spires;         // hanging spires per 8x8 cell, out of 16
    uint8_t hang;           // chance out of 16 | maximum length << 4
    uint8_t tree, tree2, chance, height;
    uint8_t minor;          // chance out of 16 | M_* << 4
    uint8_t density;        // ground plants, out of 255
} style_t;

#define B(x) B_##x
static const style_t STYLE[MC_BIOME_COUNT] = {
    [BIOME_SKY_MEADOW] = {B(GRASS), B(COARSE_DIRT), B(MOSS_BLOCK), B(COARSE_DIRT), B(DIRT),
        {B(STONE), B(ANDESITE), B(DIORITE), B(GRANITE)}, B(TUFF), B(TUFF), B(CLAY), B(DIAMOND_ORE),
        B(HANGING_ROOTS), B(HANGING_ROOTS), 0, B(OAK_LEAVES), {B(SHORT_GRASS), B(DANDELION), B(CORNFLOWER)},
        14, 9, 2, 0x15, TREE_PALM, TREE_PALM, 54, 6, 0xB5, 80},
    [BIOME_FOREST] = {B(GRASS), B(PODZOL), B(MOSS_BLOCK), B(COARSE_DIRT), B(DIRT),
        {B(STONE), B(ANDESITE), B(TUFF), B(DIORITE)}, B(DEEPSLATE), B(DRIPSTONE_BLOCK), B(GRAVEL), B(LAPIS_ORE),
        B(HANGING_ROOTS), B(HANGING_ROOTS), 0, B(OAK_LEAVES), {B(SHORT_GRASS), B(FERN), B(FERN)},
        28, 13, 4, 0x16, TREE_OAK, TREE_BIRCH, 85, 5, 0x75, 60},
    [BIOME_CLOUD_SEA] = {B(SNOW_BLOCK), B(WHITE_WOOL), B(CALCITE), B(WHITE_WOOL), B(WHITE_WOOL),
        {B(CALCITE), B(DIORITE), B(STONE), B(ANDESITE)}, B(DIORITE), B(CALCITE), B(WHITE_WOOL), B(DIAMOND_ORE),
        B(WHITE_WOOL), B(PEARLESCENT_FROGLIGHT), 0, B(OAK_LEAVES), {B(SNOW_LAYER), 0, 0},
        12, 9, 3, 0x35, TREE_CLOUD, TREE_CLOUD, 54, 5, 0x00, 40},
    [BIOME_EMBER_ISLE] = {B(BLACKSTONE), B(BASALT), B(SMOOTH_BASALT), B(BASALT), B(BLACKSTONE),
        {B(BASALT), B(BLACKSTONE), B(TUFF), B(SMOOTH_BASALT)}, B(BLACKSTONE), B(BASALT), B(GRAVEL), B(MAGMA_BLOCK),
        B(DRIP_BODY), B(DRIP_TIP), 0, B(OAK_LEAVES), {0, 0, 0},
        55, 24, 7, 0x36, TREE_NONE, TREE_NONE, 0, 0, 0x14, 0},
    [BIOME_CHERRY_GROVE] = {B(GRASS), B(MOSS_BLOCK), B(COARSE_DIRT), B(ROOTED_DIRT), B(DIRT),
        {B(STONE), B(GRANITE), B(DIORITE), B(CALCITE)}, B(TUFF), B(TUFF), B(CLAY), B(DIAMOND_ORE),
        B(HANGING_ROOTS), B(SPORE_BLOSSOM), B(MOSS_BLOCK), B(CHERRY_LEAVES),
        {B(PINK_PETALS), B(SHORT_GRASS), B(PINK_PETALS)}, 16, 10, 2, 0x13, TREE_CHERRY, TREE_CHERRY, 50, 4, 0x75, 92},
    [BIOME_SUNLIT_HIGHLANDS] = {B(GRASS), B(COARSE_DIRT), B(CALCITE), B(COARSE_DIRT), B(CALCITE),
        {B(STONE), B(CALCITE), B(DIORITE), B(QUARTZ_BLOCK)}, B(TUFF), B(DRIPSTONE_BLOCK), B(GRAVEL), B(DIAMOND_ORE),
        B(DRIP_BODY), B(DRIP_TIP), 0, B(OAK_LEAVES), {B(SHORT_GRASS), B(LILY_OF_THE_VALLEY), B(AZURE_BLUET)},
        30, 13, 5, 0x35, TREE_OAK, TREE_OAK, 55, 6, 0xBA, 60},
    [BIOME_WORLD_TREE] = {B(GRASS), B(PODZOL), B(ROOTED_DIRT), B(PODZOL), B(DIRT),
        {B(STONE), B(ANDESITE), B(TUFF), B(DRIPSTONE_BLOCK)}, B(DEEPSLATE), B(ROOTED_DIRT), B(GRAVEL), B(DIAMOND_ORE),
        B(HANGING_ROOTS), B(HANGING_ROOTS), 0, B(OAK_LEAVES), {B(FERN), B(RED_MUSHROOM), B(BROWN_MUSHROOM)},
        56, 25, 4, 0x19, TREE_NONE, TREE_NONE, 0, 0, 0x76, 34},
    [BIOME_SKY_RUINS] = {B(MOSS_BLOCK), B(GRASS), B(MOSSY_COBBLESTONE), B(MOSSY_COBBLESTONE), B(DIRT),
        {B(STONE), B(ANDESITE), B(TUFF), B(COBBLESTONE)}, B(DEEPSLATE), B(TUFF), B(GRAVEL), B(DIAMOND_ORE),
        B(CHAIN), B(CHAIN), B(CHISELED_STONE_BRICKS), B(OAK_LEAVES), {B(FERN), B(SHORT_GRASS), B(FERN)},
        36, 15, 5, 0x33, TREE_PILLAR, TREE_PILLAR, 23, 3, 0x95, 36},
    [BIOME_BADLANDS] = {B(RED_SAND), B(COARSE_DIRT), B(RED_SAND), B(COARSE_DIRT), B(TERRACOTTA),
        {B(TERRACOTTA), B(ORANGE_TERRACOTTA), B(RED_TERRACOTTA), B(WHITE_TERRACOTTA)},
        B(TERRACOTTA), B(DRIPSTONE_BLOCK), B(YELLOW_TERRACOTTA), B(GOLD_ORE),
        B(DRIP_BODY), B(DRIP_TIP), 0, B(OAK_LEAVES), {B(DEAD_BUSH), B(DEAD_BUSH), B(DEAD_BUSH)},
        52, 21, 7, 0x36, TREE_NONE, TREE_NONE, 0, 0, 0x15, 15},
    [BIOME_CRYSTAL_GROVE] = {B(GRASS), B(CALCITE), B(MOSS_BLOCK), B(CALCITE), B(DIRT),
        {B(STONE), B(CALCITE), B(TUFF), B(DIORITE)}, B(DEEPSLATE), B(CALCITE), B(GRAVEL), B(AMETHYST),
        B(DRIP_TIP), B(AMETHYST_CLUSTER), B(AMETHYST), B(OAK_LEAVES),
        {B(AZURE_BLUET), B(AZURE_BLUET), B(AZURE_BLUET)}, 50, 23, 7, 0x14, TREE_CRYSTAL, TREE_CRYSTAL, 83, 6, 0x14, 18},
    [BIOME_MUSHROOM_FIELDS] = {B(MYCELIUM), B(PODZOL), B(MYCELIUM), B(PODZOL), B(DIRT),
        {B(STONE), B(ANDESITE), B(GRANITE), B(TUFF)}, B(DEEPSLATE), B(TUFF), B(CLAY), B(DIAMOND_ORE),
        B(HANGING_ROOTS), B(HANGING_ROOTS), 0, B(OAK_LEAVES), {B(RED_MUSHROOM), B(BROWN_MUSHROOM), B(BROWN_MUSHROOM)},
        30, 15, 4, 0x15, TREE_RED_CAP, TREE_BROWN_CAP, 80, 5, 0x54, 34},
    [BIOME_LUSH_CAVES] = {B(MOSS_BLOCK), B(GRASS), B(ROOTED_DIRT), B(ROOTED_DIRT), B(DIRT),
        {B(STONE), B(ANDESITE), B(TUFF), B(DIORITE)}, B(DEEPSLATE), B(MOSS_BLOCK), B(CLAY), B(DIAMOND_ORE),
        B(CAVE_VINES_PLANT), B(CAVE_VINES), B(MOSS_BLOCK), B(AZALEA_LEAVES), {B(FERN), B(AZALEA), B(FLOWERING_AZALEA)},
        34, 15, 5, 0x36, TREE_OAK, TREE_OAK, 36, 4, 0x76, 85},
    [BIOME_ICE_SPIKES] = {B(SNOW_BLOCK), B(PACKED_ICE), B(SNOW_BLOCK), B(PACKED_ICE), B(PACKED_ICE),
        {B(STONE), B(PACKED_ICE), B(DIORITE), B(CALCITE)}, B(DEEPSLATE), B(PACKED_ICE), B(SNOW_BLOCK), B(BLUE_ICE),
        B(ICE), B(ICE), 0, B(OAK_LEAVES), {B(SNOW_LAYER), B(SNOW_LAYER), B(SNOW_LAYER)},
        30, 15, 7, 0x35, TREE_ICE, TREE_ICE, 82, 8, 0x14, 255},
};
// Nether phase: same geometry, other materials.
static const style_t NETHER = {0, 0, 0, 0, B(NETHERRACK),
    {B(NETHERRACK), B(BLACKSTONE), B(NETHERRACK), B(BASALT)}, B(BLACKSTONE), B(BASALT), B(SOUL_SOIL), B(MAGMA_BLOCK),
    B(WEEPING_VINES_PLANT), B(WEEPING_VINES), 0, 0, {0, 0, 0}, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
#undef B

const uint16_t ISLAND_SIGNATURE[MC_BIOME_COUNT] = {
    [BIOME_SKY_MEADOW] = B_SPONGE,             [BIOME_FOREST] = B_LAPIS_ORE,
    [BIOME_CLOUD_SEA] = B_PEARLESCENT_FROGLIGHT, [BIOME_EMBER_ISLE] = B_MAGMA_BLOCK,
    [BIOME_CHERRY_GROVE] = B_SPORE_BLOSSOM,    [BIOME_SUNLIT_HIGHLANDS] = B_OCHRE_FROGLIGHT,
    [BIOME_WORLD_TREE] = B_FLOWERING_AZALEA_LEAVES, [BIOME_SKY_RUINS] = B_LODESTONE,
    [BIOME_BADLANDS] = B_GOLD_ORE,             [BIOME_CRYSTAL_GROVE] = B_AMETHYST_CLUSTER,
    [BIOME_MUSHROOM_FIELDS] = B_SHROOMLIGHT,   [BIOME_LUSH_CAVES] = B_CAVE_VINES,
    [BIOME_ICE_SPIKES] = B_BLUE_ICE,
};

// Signatures that are blocks in their own right (the rest hang or grow in the crown).
static bool solid_signature(int biome) {
    return ISLAND_SIGNATURE[biome] != STYLE[biome].hang_tip && biome != BIOME_WORLD_TREE;
}

// ---------------- columns ----------------
enum { OVERWORLD, CRIMSON, WARPED, SOUL };
typedef struct {
    int16_t top, bot;
    uint8_t biome, edge, surface, base, water;
    uint8_t patch, warp, tex, lo1, hi1, lo2, hi2, hang;
} column_t;
#define HANG_LEN    3   // hang bits: decoration length below the keel
#define HANG_TIP    4   // lowest block is a spire or keel tip
#define HANG_CAVERN 8   // second carved interval reaches the cavern
#define HANG_NIB(c) ((c)->hang >> 4)

// Three independent 6-bit value fields interpolated in parallel: each lane
// has room for the 16x weighted sum.
#define LANES 0x03f0fc3fu
static uint32_t cheap_hash(uint32_t s, int x, int z) {
    return mix32(s ^ (uint32_t)x * 0x9E3779B1u ^ (uint32_t)z * 0x85EBCA77u);
}
static uint32_t lattice(uint32_t s, int x, int z) { return cheap_hash(s, x, z) & LANES; }
static uint32_t blend(uint32_t a, uint32_t b, int t, int bits) {
    return ((a * ((1u << bits) - t) + b * t) >> bits) & LANES;
}
// 8-block cells, linear.
static uint32_t field(uint32_t s, int x, int z) {
    int u = x >> 3, v = z >> 3;
    uint32_t a = blend(lattice(s,u,v), lattice(s,u+1,v), x & 7, 3);
    uint32_t b = blend(lattice(s,u,v+1), lattice(s,u+1,v+1), x & 7, 3);
    return blend(a, b, z & 7, 3);
}
// 16-block cells, smoothstep.
static uint32_t smooth_field(uint32_t s, int x, int z) {
    static const uint8_t ease[16] = {0, 0, 1, 1, 3, 4, 5, 7, 8, 9, 11, 12, 13, 15, 15, 16};
    int u = x >> 4, v = z >> 4, tx = ease[x & 15];
    uint32_t a = blend(lattice(s,u,v), lattice(s,u+1,v), tx, 4);
    uint32_t b = blend(lattice(s,u,v+1), lattice(s,u+1,v+1), tx, 4);
    return blend(a, b, ease[z & 15], 4);
}
#define LANE(f, n) ((int)((f) >> (10 * (n)) & 63))

static int warp(int t) { return ((t & 63) * 5 >> 6) - 2; }

// Sample a signed coastline and an independent Q3 height field every four
// blocks. A chunk shares 25 knots; a point recomputes just its four corners.
typedef struct { int16_t coast, height; } knot_t;
static knot_t knot(const island_t *a, int x, int z) {
    int dx = x - a->x, dz = z - a->z;
    uint32_t f = field(g_world.seed + SALT_EDGE, x, z);
    uint32_t slow = field(g_world.seed + SALT_SPINE, x >> 1, z >> 1);
    int u = dx + warp(f) + warp(slow);
    int v = dz + warp(f >> 10) + warp(slow >> 10);
    int q = 512, second = 512, peak = 0;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int d = ((sq(u - l->dx) + sq(v - l->dz)) * l->inv_r2) >> 11;
        if (d < q) { second = q; q = d; }
        else if (d < second) second = d;
        if (j && d < 192)
            peak = max(peak, (192 - d) * (4 + (j & 3)));
    }
    // Polynomial smooth minimum rounds the saddle between the two nearest
    // lobes. Limit erosion near the centre so narrow islands keep a landing.
    int coast = q - (sq(max(0, 256 + q - second)) >> 10) + LANE(f, 2) - 32;
    if (max(iabs(dx), iabs(dz)) <= 7) coast = min(coast, 144);
    // Four scales of relief: a skewed swell, 32-block hills and hollows,
    // 16-block rises and 8-block knolls. Together they keep neighbouring
    // knots under 2.7 blocks apart, so no step between columns exceeds one.
    int relief = LANE(field(g_world.seed, (2*x + z) >> 2, (2*z - x) >> 2), 2);
    int hills = LANE(smooth_field(g_world.seed + SALT_HILL, x >> 1, z >> 1), 0) - 32;
    int rises = LANE(smooth_field(g_world.seed + SALT_HILL, x, z), 1) - 32;
    int height = 20 + (relief >> 2) + (hills * 5 >> 2) + (rises * 3 >> 3) + ((LANE(f, 1) - 32) >> 3);
    if (a->shape == PLATEAU) height += 8; // a raised table, rimmed around its lake
    // Level out toward the landing and lake shores inside a cone of slope
    // half a block per block: clamping keeps the bound, unlike a fade.
    int dist = max(iabs(dx), iabs(dz));
    int cone = 4 * max(0, dist - 5);
    if (a->lake_r) cone = min(cone, 4 * max(0, max(iabs(dx - a->lake_x), iabs(dz - a->lake_z)) - a->lake_r - 3));
    height = 32 + max(-cone, min(cone, height - 32));
    if (a->shape == MESA && peak > 340) height = 128 + (peak / 300) * 32;
    if (a->shape == SPIRES) height += peak >> 2;
    if (dist <= 5) height = ISLAND_LANDING_RISE * 8;
    return (knot_t){coast, height};
}

// Keep the factor of eight until after both axes have been interpolated.
static int lerp8(int a, int b, int t) { return a * (8 - t) + b * t; }

static bool interpolate(const island_t *a, int x, int z, const knot_t *p,
                        int stride, column_t *c) {
    int dx = x - a->x, dz = z - a->z;
    if (max(iabs(dx), iabs(dz)) > a->reach) return false;
    const knot_t *b = p + stride;
    int u = (x & 3) * 2, v = (z & 3) * 2;
    int q = lerp8(lerp8(p[0].coast, p[1].coast, u), lerp8(b[0].coast, b[1].coast, u), v) >> 6;
    c->water = 0;
    if (a->lake_r) {
        // Reserve a solid shore around the entire noisy footprint of the lake.
        int r = a->lake_r, u = dx - a->lake_x, v = dz - a->lake_z;
        int d = sq(u) + sq(v);
        if (d <= sq(r + 3)) {
            q = min(q, 160);
            // Skew the basin and displace its banks independently of the coast.
            d += (u * v >> 1) + LANE(field(g_world.seed, x, z), 0) / 3 - 10;
            if (d < sq(r)) c->water = 1 + (d < sq(r - 1)) + (d < sq(r - 3));
        }
    }
    if (q >= 256) return false;
    // Share each height knot between two samples. Each row and column is
    // monotone between knots, so even a local extremum has a level neighbour.
    static const uint8_t weight[] = {0, 3, 5, 8};
    u = weight[x & 3]; v = weight[z & 3];
    int h = lerp8(lerp8(p[0].height, p[1].height, u), lerp8(b[0].height, b[1].height, u), v);
    c->edge = max(0, q);
    c->biome = a->biome;
    c->base = a->top;
    c->top = a->top + (c->water ? 4 : (h + 256) >> 9);
    return true;
}

static bool surface_at(const island_t *a, int x, int z, column_t *c) {
    int u = x & ~3, v = z & ~3;
    knot_t p[] = {knot(a,u,v), knot(a,u+4,v), knot(a,u,v+4), knot(a,u+4,v+4)};
    return interpolate(a, x, z, p, 2, c);
}

int world_surface_y(int x, int z) {
    column_t c;
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        if (max(iabs(x-a->x), iabs(z-a->z)) <= a->reach && surface_at(a, x, z, &c))
            return c.top;
    }
    return -1;
}

// Everything below the surface: keel depth, hanging spires, tunnels, cavern.
static void finish_column(int i, int x, int z, column_t *c) {
    const island_t *a = &g_world.islands[i];
    const style_t *s = &STYLE[a->biome];
    uint32_t seed = g_world.seed;
    c->surface = OVERWORLD;
    if (g_world.phase[i] == 1) {
        int region = vnoise(seed + SALT_NETHER, x, z, 3);
        c->surface = region < 72 ? SOUL : region < 156 ? CRIMSON : WARPED;
    }
    uint32_t f = field(seed + SALT_JAG, x, z);
    c->patch = LANE(f, 0); c->warp = LANE(f, 1); c->tex = LANE(f, 2);
    // A lumpy inverted mountain under every lobe, deepest at the lobe centres:
    // a thin rim and a steepening flank keep the volume about 1/3 of the prism.
    int depth = a->depth, t = 256 - c->edge;
    int keel = 2 + ((depth * t * (t + 128) / 98304) * (96 + c->tex) >> 7);
    // At most one cone-shaped spire per 8x8 cell, hanging below the keel.
    uint32_t h = cheap_hash(seed + SALT_DRIP, x >> 3, z >> 3);
    int hang = 0;
    if ((int)(h & 15) < s->spires) {
        int ax = iabs((x & 7) - 2 - (int)(h >> 4 & 3)), az = iabs((z & 7) - 2 - (int)(h >> 6 & 3));
        int len = 4 + (int)((h >> 8) % (unsigned)(4 + depth / 3));
        int extra = len - (2 * max(ax, az) + min(ax, az)) * len / 6;
        if (extra > 0) {
            keel += extra;
            if (!ax && !az) hang |= HANG_TIP;
        }
    }
    if (x == a->x && z == a->z) hang |= HANG_TIP;
    c->bot = max(20, min(a->top, c->top) - keel); // hollows may dip below the base
    uint32_t r = cheap_hash(seed ^ SALT_DRIP, x, z);
    if ((int)(r & 15) < (s->hang & 15)) hang |= 1 + (int)((r >> 4) % (unsigned)(s->hang >> 4));
    if ((hang & HANG_TIP) && !solid_signature(a->biome) && !(hang & HANG_LEN)) hang |= 1;
    // Two tunnel networks along the zero contours of smooth noise, plus an
    // optional lens-shaped cavern. All stay at least five blocks under the top.
    int ceiling = c->top - 5;
    c->lo1 = c->lo2 = 255;
    c->hi1 = c->hi2 = 0;
    uint32_t g = smooth_field(seed + SALT_CAVE, x, z);
    int ra = iabs(LANE(g, 0) - 32), rb = iabs(LANE(g, 1) - 32), el = LANE(g, 2);
    if (depth >= 20 && ra < 3) {
        int y = a->top - 8 - (el >> 4);
        c->lo1 = y - 1; c->hi1 = min(ceiling, y + 2 - ra);
    }
    if (depth >= 30 && rb < 3) {
        int y = a->top - depth / 2 + (el >> 3) - 4;
        c->lo2 = y - 1; c->hi2 = min(ceiling, y + 2 - rb);
    }
    if (a->cavern) {
        int dx = x - a->x - a->peak_x + warp(f), dz = z - a->z - a->peak_z + warp(f >> 10);
        int r2 = sq(a->cavern), d2 = sq(dx) + sq(dz);
        if (d2 < r2) {
            int lens = (depth * 3 / 10) * (r2 - d2) / r2, mid = a->top - depth / 2;
            int lo = c->tex > 55 ? c->bot - 1 : mid - lens / 2; // rare chimney to the underside
            c->lo2 = min(c->lo2, lo);
            c->hi2 = max(c->hi2, min(ceiling, mid + lens));
            hang |= HANG_CAVERN;
        }
    }
    if (hang & HANG_TIP) {
        if (c->lo1 <= c->bot) c->lo1 = c->bot + 1;
        if (c->lo2 <= c->bot) c->lo2 = c->bot + 1;
    }
    c->hang = hang | (r >> 12 & 15) << 4;
    if (iabs(x - a->x) <= 1 && iabs(z - a->z) <= 1) c->edge = 255;
    // The outcrop: three flush surface blocks, flagged in the spare top bit of patch.
    int u = x - a->x - a->crop_x, v = z - a->z - a->crop_z;
    if ((a->crop_x | a->crop_z) && !g_world.phase[i] && u >= 0 && v >= 0 && u + v <= 1) c->patch |= 0x80;
}

// ---------------- island layout ----------------
static uint32_t next_random(uint32_t *rng) {
    return *rng = mix32(*rng + 0x9E3779B9u);
}

static void add_lobe(island_t *a, int dx, int dz, int r) {
    lobe_t *l = &a->lobes[a->lobe_count++];
    l->dx = dx;
    l->dz = dz;
    l->radius = r;
    l->inv_r2 = ((1 << 19) + r*r - 1) / (r*r);
    a->reach = max(a->reach, max(iabs(dx), iabs(dz)) + r + 6);
}

static const int8_t dir[16][2] = {
    {16,0},{15,6},{11,11},{6,15},{0,16},{-6,15},{-11,11},{-15,6},
    {-16,0},{-15,-6},{-11,-11},{-6,-15},{0,-16},{6,-15},{11,-11},{15,-6}
};

static void satellite(island_t *a, uint32_t seed, int x, int z, int r) {
    uint32_t f = field(seed, x >> 1, z >> 1);
    x += warp(f);
    z += warp(f >> 10);
    // Keep a neck even where displacement pushes adjacent discs apart.
    int j = a->lobe_count, parent = 0;
    if (a->shape == RIDGE || a->shape == CRESCENT) {
        int arm = a->shape == RIDGE ? 2 : 3;
        if ((j - 1) % arm) parent = j - 1;
    }
    const lobe_t *prev = &a->lobes[parent];
    while (sq(x - prev->dx) + sq(z - prev->dz) > sq(r + prev->radius - 4)) {
        x += (x < prev->dx) - (x > prev->dx);
        z += (z < prev->dz) - (z > prev->dz);
    }
    add_lobe(a, x, z, r);
}

static void shape(island_t *a, int size, uint32_t *rng, bool fallback) {
    uint32_t seed = next_random(rng) + SALT_SPINE;
    int d = next_random(rng) & 15;
    int r = size;
    if (a->shape == RIDGE || a->shape == CRESCENT) r = max(7, size / 2);
    if (fallback) r = 22;
    if (a->biome == BIOME_WORLD_TREE && !fallback) r = 18; // room for the giant's roots
    a->r = r;
    a->reach = a->lobe_count = 0;
    add_lobe(a, 0, 0, r);
    if (fallback) {
        add_lobe(a, 0, 0, 20); // a plain disc reaching 19..27 blocks
    } else if (a->biome == BIOME_WORLD_TREE) {
        satellite(a, seed, 9, 8, 13);
        satellite(a, seed, 8, -11, 14);
    } else if (a->shape == RIDGE) {
        // Walk both ways along a bending spine, tapering at the ends.
        int bend = (int)(next_random(rng) % 3) - 1;
        for (int side = -1; side <= 1; side += 2) {
            int x = 0, z = 0;
            for (int k = 0; k < 2; ++k) {
                int angle = (d + side * bend * k) & 15;
                x += side * dir[angle][0] * r * 5 / 64;
                z += side * dir[angle][1] * r * 5 / 64;
                satellite(a, seed, x, z, r - k * (r / 5));
            }
        }
    } else if (a->shape == CRESCENT) {
        // The landing is on the back of a horseshoe surrounding open sky.
        for (int side = -1; side <= 1; side += 2) {
            for (int k = 1; k <= 3; ++k) {
                int angle = (d + side * k * 2) & 15;
                int x = (dir[angle][0] - dir[d][0]) * r / 8;
                int z = (dir[angle][1] - dir[d][1]) * r / 8;
                satellite(a, seed, x, z, r);
            }
        }
    } else {
        int n = a->shape == SPIRES ? 5 : 2 + (int)(seed % 3);
        int stride = a->shape == SPIRES ? 3 : 3 + ((seed >> 5) & 3);
        for (int k = 0; k < n; ++k) {
            int offset = (r * (12 + next_random(rng) % 10)) >> 4;
            int radius = (r * (9 + next_random(rng) % 5)) >> 4;
            satellite(a, seed, dir[d][0] * offset / 16, dir[d][1] * offset / 16, radius);
            d = (d + stride) & 15;
        }
    }
    // A cavern under medium and deep islands, a lake on plateaus and
    // sometimes a pond on a broad satellite of a ridge or crescent.
    a->cavern = a->depth >= 30 ? 4 + r / 2 : 0;
    a->peak_x = (int)(next_random(rng) % 7) - 3;
    a->peak_z = (int)(next_random(rng) % 7) - 3;
    a->lake_r = 0;
    if (a->shape == PLATEAU) {
        a->lake_x = r / 2; a->lake_z = 0; a->lake_r = r / 4;
    } else if (!fallback && a->biome != BIOME_FOREST && a->shape != MESA && a->shape != SPIRES &&
               next_random(rng) % 5 < 2) {
        for (int k = a->lobe_count - 1; k > 0; --k) {
            const lobe_t *l = &a->lobes[k];
            if (l->radius >= 9 && max(iabs(l->dx), iabs(l->dz)) >= 14) {
                a->lake_x = l->dx; a->lake_z = l->dz; a->lake_r = 4;
                break;
            }
        }
    }
}

// Walk inward from outside so a satellite beyond a notch still counts.
static int facing_edge(const island_t *a, int dx, int dz, column_t *c) {
    int k = a->reach;
    while (!surface_at(a, a->x + dx*k, a->z + dz*k, c)) --k;
    return k;
}

static bool crosses(const island_t *a, const island_t *b, const island_t *other) {
    return other->x + other->reach >= min(a->x, b->x) &&
           other->x - other->reach <= max(a->x, b->x) &&
           other->z + other->reach >= min(a->z, b->z) &&
           other->z - other->reach <= max(a->z, b->z);
}

static bool place(int i, uint32_t *rng) {
    static const int8_t dirs[4][2] = {{1,0},{0,1},{-1,0},{0,-1}};
    island_t *a = &g_world.islands[i];
    a->parent = next_random(rng) % i;
    const island_t *p = &g_world.islands[a->parent];
    int d = next_random(rng) & 3;
    int dx = dirs[d][0], dz = dirs[d][1];
    int distance = p->reach + a->reach + 9 + next_random(rng) % 8;
    a->x = p->x + dx * distance;
    a->z = p->z + dz * distance;
    if (max(iabs(a->x), iabs(a->z)) + a->reach > WORLD_RADIUS) return false;
    for (int j = 0; j < i; ++j) {
        const island_t *b = &g_world.islands[j];
        if (max(iabs(a->x - b->x), iabs(a->z - b->z)) < a->reach + b->reach + 9)
            return false;
        // Reserve both the proposed corridor and all previously accepted ones.
        if (b != p && crosses(p, a, b)) return false;
        if (j && crosses(b, &g_world.islands[b->parent], a)) return false;
    }
    a->top = p->top + 16 * ((int)(next_random(rng) % 3) - 1);
    if (a->top < ISLAND_Y_MIN || a->top > ISLAND_Y_MAX) a->top = 128;
    column_t from, to;
    int gap = distance - facing_edge(p, dx, dz, &from) - facing_edge(a, -dx, -dz, &to) - 1;
    // Count empty columns. The edge block centres are one block farther apart.
    return gap >= 8 && gap <= 40 && iabs(from.top - to.top) <= 16;
}

// Recovery grid (74 blocks apart) and the parent of each slot.
static const int8_t FALLBACK[ISLANDS_MAX][3] = {
    {0,0,0}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {1,1,1}, {-1,1,2}, {1,-1,1}, {-1,-1,2}, {2,0,1}, {2,1,9}
};

// A crowded archipelago can wall itself in: start over a few times with
// fresh choices before falling back to the grid.
#define LAYOUT_ATTEMPTS 4
static void place_outcrops(void);
static void init_layout(uint32_t seed, int attempt) {
    bool fallback = attempt == LAYOUT_ATTEMPTS;
    memset(&g_world, 0, sizeof g_world);
    g_world.seed = seed;
    uint32_t rng = seed + (uint32_t)attempt * 0x6A09E667u;
    // Rock bands: runs of 2..6 levels, never the same class twice in a row.
    for (int y = 0, prev = -1; y < (int)sizeof g_world.strata; ) {
        uint32_t h = next_random(&rng);
        int cls = h & 1 ? 0 : h & 2 ? 1 : 2 + (h >> 2 & 1);
        if (cls == prev) cls = (cls + 1 + (h >> 3 & 1)) & 3;
        for (int n = 2 + (h >> 8) % 5; n-- && y < (int)sizeof g_world.strata; ) g_world.strata[y++] = cls;
        prev = cls;
    }
    // Home, every progression island, one lake island, then repeats of any type.
    int count = ISLANDS_MIN + next_random(&rng) % (ISLANDS_MAX - ISLANDS_MIN + 1);
    uint8_t biomes[ISLANDS_MAX] = {BIOME_FOREST, BIOME_CRYSTAL_GROVE, BIOME_EMBER_ISLE, BIOME_CLOUD_SEA,
        BIOME_WORLD_TREE, BIOME_SKY_RUINS, BIOME_BADLANDS, next_random(&rng) & 1 ? BIOME_SKY_MEADOW : BIOME_LUSH_CAVES};
    for (int i = 8; i < count; ++i) {
        int b = next_random(&rng) % (MC_BIOME_COUNT - 1);
        biomes[i] = b + (b >= BIOME_FOREST);
    }
    for (int i = count - 1; i > 1; --i) {
        int j = 1 + next_random(&rng) % i;
        uint8_t tmp = biomes[i]; biomes[i] = biomes[j]; biomes[j] = tmp;
    }
    for (int i = 0; i < count; ++i) {
        island_t *a = &g_world.islands[i];
        const style_t *s = &STYLE[biomes[i]];
        a->biome = biomes[i];
        a->top = 128;
        a->shape = next_random(&rng) & 1 ? RIDGE : CRESCENT;
        if (!i || a->biome == BIOME_SKY_RUINS || a->biome == BIOME_WORLD_TREE) a->shape = RIDGE;
        if (a->biome == BIOME_ICE_SPIKES || (a->biome == BIOME_CRYSTAL_GROVE && rng & 1)) a->shape = SPIRES;
        if (a->biome == BIOME_BADLANDS || a->biome == BIOME_EMBER_ISLE) a->shape = MESA;
        if (a->biome == BIOME_LUSH_CAVES || a->biome == BIOME_SKY_MEADOW) a->shape = PLATEAU;
        int size = 12 + next_random(&rng) % 8;
        if (next_random(&rng) % 5 == 0) size = 22 + next_random(&rng) % 4;
        if (a->shape == PLATEAU) size = max(size, 17);
        a->depth = s->depth + (fallback ? 0 : next_random(&rng) % s->depth_span);
        shape(a, i ? size : 22, &rng, fallback);
        if (!i) continue;
        if (fallback) {
            a->x = FALLBACK[i][0] * 74;
            a->z = FALLBACK[i][1] * 74;
            a->parent = FALLBACK[i][2];
        } else {
            int tries = 0;
            while (!place(i, &rng)) {
                // Reorient asymmetric islands if their long side faces away
                // from all available corridors.
                if ((tries & 31) == 31) shape(a, size, &rng, false);
                if (++tries == 512) {
                    init_layout(seed, attempt + 1);
                    return;
                }
            }
        }
    }
    g_world.island_count = count;
    g_world.spawn_y = g_world.islands[0].top + ISLAND_LANDING_RISE + 1;
    place_outcrops();
}

void world_init(uint32_t seed) { init_layout(seed, 0); }
#ifdef PLATFORM_PC
void world_init_fallback(uint32_t seed) { init_layout(seed, LAYOUT_ATTEMPTS); }
#endif

// ---------------- blocks ----------------
static uint16_t ground(int x, int z, const column_t *c, const style_t *s) {
    if (c->surface != OVERWORLD) {
        if (c->surface == CRIMSON) return B_CRIMSON_NYLIUM;
        if (c->surface == WARPED) return B_WARPED_NYLIUM;
        return hash2(g_world.seed + SALT_DECOR, x, z) & 1 ? B_SOUL_SAND : B_SOUL_SOIL;
    }
    if (c->patch & 0x80) return OUTCROP_BLOCK(c->biome);
    if (c->edge == 255) return s->top;
    // Peaks of mesas and spires carry the signature in places.
    if (c->top - c->base >= 18 && (c->warp & 7) == 0 && solid_signature(c->biome))
        return ISLAND_SIGNATURE[c->biome];
    if (iabs(c->patch - 32) < 2) return s->path;
    return c->patch < 14 ? s->alt1 : c->patch > 49 ? s->alt2 : s->top;
}

// The signature, or the Nether's glowstone, if it is a block of its own.
static uint16_t solid_sig(const column_t *c) {
    if (c->surface != OVERWORLD) return B_GLOWSTONE;
    return solid_signature(c->biome) ? ISLAND_SIGNATURE[c->biome] : 0;
}

// Paint levels ylo..yhi of one column into out[(y - ylo) * stride], layer by
// layer from the lowest precedence up. Chunk fill and the point sampler both
// use this, so they agree by construction. cell[n * cstep] is the hash of the
// n-th 8-level cell from ylo & ~7: it places at most one ore vein or blob
// patch per 8x8x8 cell, entirely inside the cell.
static void paint(const column_t *c, int x, int z, int ylo, int yhi,
                  uint16_t *out, int stride, const uint32_t *cell, int cstep) {
#define SPAN(a, b, block) for (int y = max(a, ylo), e_ = min(b, yhi); y <= e_; ++y) \
                              out[(y - ylo) * stride] = (block)
    bool nether = c->surface != OVERWORLD;
    const style_t *s = nether ? &NETHER : &STYLE[c->biome];
    int top = c->top, bot = c->bot, len = c->hang & HANG_LEN;
    if (yhi < bot - len || ylo > top) return;
    // Undulating rock bands of random thickness, the deep keel and its skin.
    int w = c->warp >> 3;
    SPAN(bot, top, s->rock[g_world.strata[y + w]]);
    SPAN(bot, min(top, bot + 1 + (top - bot) / 6 + (c->tex & 3)), s->deep);
    for (int base = ylo & ~7, n = 0; base <= yhi; base += 8, n += cstep) {
        uint32_t h = cell[n];
        int kind = h & 7, axis = h >> 9 & 3;
        if (kind < 2) continue;
        int dx = (x & 7) - 2 - (int)(h >> 3 & 3), dz = (z & 7) - 2 - (int)(h >> 7 & 3);
        int room = (kind < 4 ? 12 : 4) + (int)(h >> 11 & 3) - sq(dx) * (axis ? 3 : 1) - sq(dz) * (axis == 2 ? 1 : 3);
        if (room < 0) continue;
        room /= axis == 1 ? 1 : 3;
        int reach = room >= 9 ? 3 : room >= 4 ? 2 : room >= 1, mid = base + 2 + (int)(h >> 5 & 3);
        static const uint16_t ores[2][3] = {{B_COAL_ORE, B_IRON_ORE, B_COPPER_ORE},
                                            {B_NETHER_QUARTZ_ORE, B_NETHER_GOLD_ORE, B_NETHER_QUARTZ_ORE}};
        uint16_t b = kind < 4 ? s->blob : kind < 7 ? ores[nether][kind - 4] : s->special;
        int limit = kind < 5 ? top : b == B_DIAMOND_ORE ? top - 20 : top - 8;
        // Clamped to its own cell so a point query, which sees only that cell, agrees.
        SPAN(max(max(bot, base), mid - reach), min(min(limit, base + 7), mid + reach), b);
    }
    SPAN(bot, bot + 1, s->under);
    // Soil and ground cover.
    if (nether) {
        if (c->surface == SOUL) SPAN(max(bot, top - 2), top, B_SOUL_SOIL);
        SPAN(top, top, ground(x, z, c, s));
    } else if (c->water) {
        SPAN(max(bot, top - 3), top, top - y < c->water ? B_WATER : B_CLAY);
    } else if (c->biome == BIOME_SKY_MEADOW && c->edge > 174 && c->edge != 255) {
        SPAN(max(bot, top - 3), top, top - y < 2 ? B_SAND : B_SANDSTONE);
    } else {
        SPAN(max(bot, top - 1 - (c->tex >> 4)), top - 1, s->soil);
        SPAN(top, top, ground(x, z, c, s));
    }
    // Signatures on keel and spire tips and in the cavern ceiling.
    uint16_t sig = solid_sig(c);
    if (c->hang & HANG_TIP) SPAN(bot, bot, sig ? sig : s->mount ? s->mount : s->under);
    if (c->hang & HANG_CAVERN) {
        uint16_t lining = sig && HANG_NIB(c) >= 14 ? sig : s->mount;
        if (lining) SPAN(max(bot, c->hi2 + 1), min(top, c->hi2 + 1), lining);
    }
    // Tunnels and the cavern, then whatever hangs from the cavern and keel.
    SPAN(max(bot, c->lo1), min(top, c->hi1), B_AIR);
    SPAN(max(bot, c->lo2), min(top, c->hi2), B_AIR);
    if ((c->hang & HANG_CAVERN) && HANG_NIB(c) < 4 && c->lo2 <= c->hi2)
        SPAN(max(bot, c->hi2), min(top, c->hi2), s->hang_tip);
    bool open = (bot >= c->lo1 && bot <= c->hi1) || (bot >= c->lo2 && bot <= c->hi2);
    if (!open && len) {
        bool rare = (c->hang & HANG_TIP) || !HANG_NIB(c);
        SPAN(bot - len + 1, bot - 1, s->hang_body);
        SPAN(bot - len, bot - len, rare ? s->hang_tip : s->hang_body);
    }
#undef SPAN
}

// Single-block ground cover. Plant kinds follow the smooth patch field.
static uint16_t decor_block(int32_t x, int32_t z, const column_t *c) {
    if (c->edge > 235 || c->water || (c->patch & 0x80)) return B_AIR;
    uint32_t h = hash2(g_world.seed + SALT_DECOR, x, z);
    if (c->surface != OVERWORLD) {
        uint32_t r = h % 1000;
        if (r >= 155 || c->surface == SOUL) return B_AIR;
        if (c->surface == CRIMSON) return r < 38 ? B_CRIMSON_FUNGUS : B_CRIMSON_ROOTS;
        return r < 38 ? B_WARPED_FUNGUS : B_WARPED_ROOTS;
    }
    const style_t *s = &STYLE[c->biome];
    if ((int)(h & 255) > s->density || iabs(c->patch - 32) < 2) return B_AIR;
    if (c->biome == BIOME_SKY_MEADOW && c->edge > 174) return B_AIR;
    if (c->top - c->base >= 18 && (c->warp & 7) == 0) return B_AIR;
    return s->plant[c->patch < 14 ? 1 : c->patch > 49 ? 2 : 0];
}

static uint16_t tree_block(const tree_t *t, int dx, int dy, int dz, uint32_t leafhash) {
    int H = t->height;
    uint16_t log, leaves;
    switch (t->type) {
    case TREE_ICE: log = leaves = B_PACKED_ICE; break;
    case TREE_RED_CAP: log = B_MUSHROOM_STEM; leaves = B_RED_MUSHROOM_BLOCK; break;
    case TREE_BROWN_CAP: log = B_MUSHROOM_STEM; leaves = B_BROWN_MUSHROOM_BLOCK; break;
    case TREE_CRIMSON: log = B_CRIMSON_STEM; leaves = B_NETHER_WART_BLOCK; break;
    case TREE_WARPED:  log = B_WARPED_STEM;  leaves = B_WARPED_WART_BLOCK; break;
    case TREE_BIRCH:  log = B_BIRCH_LOG;  leaves = B_BIRCH_LEAVES;  break;
    case TREE_CHERRY: log = B_CHERRY_LOG; leaves = B_CHERRY_LEAVES; break;
    default:          log = B_OAK_LOG;    leaves = B_OAK_LEAVES;    break;
    }
    if (!dx && !dz && dy < H && t->type <= TREE_WARPED) return log;
    int ax = iabs(dx), az = iabs(dz);
    switch (t->type) {
    case TREE_ICE:
        if (dy <= H && ax + az <= (H - dy) / 4) return leaves;
        break;
    case TREE_RED_CAP:
        if (dy == H && ax <= 1 && az <= 1) return leaves;
        if (dy >= H - 3 && dy < H && max(ax, az) == 2 && ax + az < 4) return leaves;
        break;
    case TREE_BROWN_CAP:
        if (dy == H && ax + az <= 5) return leaves;
        break;
    case TREE_ANCIENT: {
        // Flared roots, a tapering bole and four rising limbs under a broad crown.
        int r2 = sq(dx) + sq(dz);
        int r = max(ax, az), side = min(ax, az);
        if (r2 <= (dy < 5 ? 10 : dy < 14 ? 6 : 3) && dy < H) return B_DARK_OAK_LOG;
        if (side <= 1 && r < 12 && iabs(dy - 10 - r) <= 1) return B_DARK_OAK_LOG;
        if (dy < 6 && r + side*2 + dy < 9) return B_DARK_OAK_LOG;
        int crown = H - (r2 >> 6);
        if (r2 < 425 + (int)(leafhash & 31) && dy >= crown - 4 && dy <= crown + 1)
            return (leafhash >> 8 & 15) ? B_OAK_LEAVES : B_FLOWERING_AZALEA_LEAVES; // golden-apple leaves
        break;
    }
    case TREE_ARCH:
        if (dz || ax > 3) break;
        if (ax == 3 || (ax == 2 && dy >= H - 1) || (dy == H && dx <= 0)) {
            if (dy > H || (dx == 3 && dy >= H - 1)) break;
            return leafhash % 5 == 0 ? B_CRACKED_STONE_BRICKS :
                   leafhash & 1 ? B_MOSSY_STONE_BRICKS : B_STONE_BRICKS;
        }
        break;
    case TREE_PILLAR:
        if (!dx && !dz && dy < H) return leafhash & 1 ? B_MOSSY_STONE_BRICKS : B_STONE_BRICKS;
        break;
    case TREE_CLOUD:
        if (dy <= 2 && sq(ax) + sq(az) + 3*sq(dy) <= H + 2) return B_WHITE_WOOL;
        break;
    case TREE_PALM:
        if (!dx && !dz && dy < H) return B_JUNGLE_LOG;
        if ((!ax || !az || ax == az) && dy == H - (max(ax, az) == 3) &&
            (ax != az || ax < 3)) return B_JUNGLE_LEAVES;
        break;
    case TREE_CRYSTAL:
        if (!dx && !dz && dy < H) return B_AMETHYST;
        if (dy == H && !ax && !az) return B_SEA_LANTERN;
        if (dy >= H - 2 && sq(ax) + sq(az) + 2*sq(dy - H + 1) <= 10)
            return B_PURPLE_STAINED_GLASS;
        break;
    case TREE_CRIMSON:
    case TREE_WARPED:
        if (dy >= H - 2 && dy <= H && ax + az <= (dy == H ? 2 : 3) && ax <= 2 && az <= 2)
            return (leafhash & 15) == 0 ? B_SHROOMLIGHT : leaves;
        break;
    case TREE_OAK:
    case TREE_BIRCH:
        if (dy == H - 3 || dy == H - 2) {
            if (ax <= 2 && az <= 2) {
                if (ax == 2 && az == 2 && (leafhash & 1)) return B_AIR;
                return leaves;
            }
        } else if (dy == H - 1) {
            if (ax <= 1 && az <= 1) {
                if (ax == 1 && az == 1 && (leafhash & 2)) return B_AIR;
                return leaves;
            }
        } else if (dy == H) {
            if (ax + az <= 1) return leaves;
        }
        break;
    case TREE_CHERRY:
        if (dy == H - 1 || dy == H) {
            if (ax <= 3 && az <= 3 && ax + az <= 4) return leaves;
        } else if (dy == H - 2 || dy == H + 1) {
            if (ax <= 2 && az <= 2 && ax + az <= 3) return leaves;
        }
        break;
    // Minor features for open ground.
    case TREE_BOULDER:
        if (sq(ax) + sq(az) + 3*sq(dy) <= H) return STYLE[t->biome].rock[1];
        break;
    case TREE_BUSH:
        if (dy <= 1 && ax + az + dy <= 1 + (H & 1)) return STYLE[t->biome].leaf;
        break;
    case TREE_LOG:
        if (!dy && (H & 1 ? !dz && ax <= 2 : !dx && az <= 2)) return H & 1 ? B_OAK_LOG_X : B_OAK_LOG_Z;
        break;
    case TREE_CIRCLE:
        if (!dy && ((ax == 3 && !az) || (az == 3 && !ax) || (ax == 2 && az == 2)))
            return leafhash & 2 ? B_MOSSY_COBBLESTONE : B_COBBLESTONE;
        break;
    }
    return B_AIR;
}

// ---------------- shared feature sampling ----------------
typedef struct {
    uint8_t count, ids[ISLAND_COUNT];
} candidates_t;

// Include canopy roots just outside the requested rectangle.
static void candidates(candidates_t *near, int x, int z, int width, uint8_t *biome) {
    near->count = 0;
    if (x > WORLD_LIMIT || x <= -WORLD_LIMIT - width ||
        z > WORLD_LIMIT || z <= -WORLD_LIMIT - width) return;
    int best = INT32_MAX;
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        int dx = a->x - x, dz = a->z - z;
        if (biome) {
            int d2 = sq(dx - 8) + sq(dz - 8);
            if (d2 < best) { best = d2; *biome = a->biome; }
        }
        int r = a->reach + 3;
        if (dx < -r || dx >= width + r || dz < -r || dz >= width + r) continue;
        // A wet knot can lie at most 1.18 radii from its nearest
        // warped centre. Add the warp and distance to a corner:
        // 0.18*32 + sqrt(32) + sqrt(18) < 16 extra blocks.
        if (width == 16) {
            int j = 0;
            for (; j < a->lobe_count; ++j) {
                const lobe_t *l = &a->lobes[j];
                int u = dx + l->dx, v = dz + l->dz;
                if (sq(max(0, max(-u, u-15))) + sq(max(0, max(-v, v-15))) <= sq(l->radius + 16))
                    break;
            }
            if (j == a->lobe_count) continue;
        }
        near->ids[near->count++] = i;
    }
}

static const island_t *column_at(const candidates_t *near, int x, int z, column_t *c) {
    for (int j = 0; j < near->count; ++j) {
        int i = near->ids[j];
        const island_t *a = &g_world.islands[i];
        if (max(iabs(x-a->x), iabs(z-a->z)) > a->reach) continue;
        if (surface_at(a, x, z, c)) {
            finish_column(i, x, z, c);
            return a;
        }
    }
    return NULL;
}

// Prefer sheltered sites. Clip all crowns to terrain during painting.
static bool crown_fits(const island_t *a, int x, int z, int margin) {
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int r = l->radius - margin;
        if (r >= 0 && sq(x - a->x - l->dx) + sq(z - a->z - l->dz) <= sq(r)) return true;
    }
    return false;
}

static int crown_radius(int type) {
    return type == TREE_ANCIENT ? 21 : type <= TREE_BIRCH || type >= TREE_BOULDER ? 2 + (type == TREE_CIRCLE) : 3;
}

// At most four 8-block cells per axis for a chunk with a 3-block halo,
// or two per axis for a point. Preserve cell order for overlapping crowns.
_Static_assert(CG_MAX_TREES >= 17, "tree list too small");
static int trees_at(const candidates_t *near, int x, int z, int width, tree_t *trees) {
    int n = 0;
    // One landmark per special island. Both bounding boxes are inside the
    // island's reach, hence at most one additional feature per point.
    for (int j = 0; j < near->count; ++j) {
        int i = near->ids[j];
        const island_t *a = &g_world.islands[i];
        if (g_world.phase[i] || (a->biome != BIOME_WORLD_TREE && a->biome != BIOME_SKY_RUINS)) continue;
        bool giant = a->biome == BIOME_WORLD_TREE;
        int tx = a->x + (giant ? 6 : 0), tz = a->z + (giant ? 0 : 6);
        int type = giant ? TREE_ANCIENT : TREE_ARCH;
        int r = crown_radius(type);
        if (tx < x-r || tx >= x+width+r || tz < z-r || tz >= z+width+r) continue;
        *trees++ = (tree_t){tx-x, tz-z, a->top+1, type, giant ? 26 : 10, a->biome};
        ++n;
    }
    for (int gz = (z - 3) >> 3; gz <= (z + width + 2) >> 3; ++gz) {
        for (int gx = (x - 3) >> 3; gx <= (x + width + 2) >> 3; ++gx) {
            uint32_t h = hash2(g_world.seed + SALT_TREE, gx, gz);
            bool starter = gx == 0 && gz == 0;
            int tx = starter ? 5 : gx * 8 + 1 + (int)(h % 6);
            int tz = starter ? 0 : gz * 8 + 1 + (int)((h >> 8) % 6);
            // A narrow arm may have only a few valid crown centres. Anchor
            // one tree in the cell containing each such satellite's centre.
            bool anchor = false;
            for (int j = 0; j < near->count; ++j) {
                const island_t *a = &g_world.islands[near->ids[j]];
                if (!near->ids[j] || a->r >= 20) continue;
                for (int k = 1; k < a->lobe_count; ++k) {
                    int u = a->x + a->lobes[k].dx, v = a->z + a->lobes[k].dz;
                    if ((u >> 3) == gx && (v >> 3) == gz) {
                        tx = u; tz = v;
                        anchor = true;
                    }
                }
            }
            if (tx < x - 3 || tx > x + width + 2 || tz < z - 3 || tz > z + width + 2) continue;
            if (!starter && (sq(tx) + sq(tz) < 25 || sq(tx - 5) + sq(tz) < 16)) continue;
            column_t c;
            const island_t *a = column_at(near, tx, tz, &c);
            if (!a || c.water) continue;
            if (!starter && max(iabs(tx - a->x), iabs(tz - a->z)) <= 4) continue;
            const style_t *s = &STYLE[c.biome];
            int chance = starter ? 100 : s->chance, type = s->tree, height = s->height;
            if (!starter && (h & (1u << 28))) type = s->tree2;
            if (c.surface != OVERWORLD) {
                if (c.surface == SOUL) continue;
                chance = 58;
                type = c.surface == CRIMSON ? TREE_CRIMSON : TREE_WARPED;
                height = 5;
            }
            if (type == TREE_NONE || (!anchor && (int)((h >> 16) % 100) >= chance) ||
                (!starter && !crown_fits(a, tx, tz, 8))) {
                // Otherwise maybe a boulder, bush, fallen log or stone circle.
                int mask = s->minor >> 4;
                if (c.surface != OVERWORLD || (int)(h >> 20 & 15) >= (s->minor & 15) ||
                    !crown_fits(a, tx, tz, 7)) continue;
                int pick = h >> 24 & 3;
                while (!(mask >> pick & 1)) pick = (pick + 1) & 3;
                if (pick == 3 && (h >> 26 & 1)) pick = 0;
                if (!(mask & 1) && !pick) continue;
                type = TREE_BOULDER + pick;
                height = pick == 3 ? 2 : pick ? (int)(h >> 29) : 2 + (int)(h >> 30);
            }
            *trees++ = (tree_t){tx - x, tz - z, c.top + 1, type, height + ((h >> 24) % 3) * (type < TREE_BOULDER), c.biome};
            ++n;
        }
    }
    return n;
}

// Ground-level features rest on the ground: never above a lower column.
static uint16_t tree_at(const tree_t *t, int x, int y, int z, int dx, int dz, int top) {
    int dy = y - (t->type == TREE_CIRCLE ? top + 1 : t->y); // each stone sits on its own column
    if (dy < 0 || dy > t->height + 1 || max(iabs(dx), iabs(dz)) > crown_radius(t->type)) return B_AIR;
    if (t->type == TREE_CIRCLE ? (unsigned)(top + 1 - t->y) > 2 : t->type >= TREE_BOULDER && top + 1 < t->y) return B_AIR;
    if (t->type == TREE_ANCIENT && dy < 6 && top + 1 < t->y && max(iabs(dx), iabs(dz)) > 2) return B_AIR;
    return tree_block(t, dx, dy, dz, hash3(g_world.seed + SALT_LEAF, x, y, z));
}

// ---------------- chunk generation ----------------
void chunkgen_prepare(chunkgen_t *g, int32_t cx, int32_t cz) {
    g->cx = cx; g->cz = cz;
    g->min_y = 32767; g->max_y = -1;
    g->tree_count = 0;
    g->chunk_biome = BIOME_PLAINS;
    int x0 = cx * 16, z0 = cz * 16;
    candidates_t near;
    candidates(&near, x0, z0, 16, &g->chunk_biome);
    memset(g->top, 0xff, sizeof g->top);
    if (near.count) {
        int best = INT32_MAX;
        for (int j = 0; j < near.count; ++j) {
            int id = near.ids[j];
            const island_t *a = &g_world.islands[id];
            knot_t grid[25];
            for (int z = 0; z < 5; ++z)
                for (int x = 0; x < 5; ++x)
                    grid[5*z+x] = knot(a, x0 + 4*x, z0 + 4*z);
            for (int i = 0; i < 256; ++i) {
                int x = i & 15, z = i >> 4;
                column_t c;
                if (!interpolate(a, x0+x, z0+z, grid + (z>>2)*5 + (x>>2), 5, &c)) continue;
                finish_column(id, x0+x, z0+z, &c);
                int d = sq(x - 8) + sq(z - 8);
                if (d < best) { best = d; g->chunk_biome = c.biome; }
                g->top[i] = c.top; g->bot[i] = c.bot; g->biome[i] = c.biome;
                g->edge[i] = c.edge; g->surface[i] = c.surface;
                g->base[i] = c.base; g->water[i] = c.water;
                g->patch[i] = c.patch; g->warp[i] = c.warp; g->tex[i] = c.tex;
                g->lo1[i] = c.lo1; g->hi1[i] = c.hi1; g->lo2[i] = c.lo2; g->hi2[i] = c.hi2;
                g->hang[i] = c.hang;
                g->min_y = min(g->min_y, c.bot - (c.hang & HANG_LEN));
                g->max_y = max(g->max_y, c.top + 1);
            }
        }
        g->tree_count = trees_at(&near, x0, z0, 16, g->trees);
        for (int i = 0; i < g->tree_count; ++i) {
            const tree_t *t = &g->trees[i];
            g->min_y = min(g->min_y, t->y);
            g->max_y = max(g->max_y, t->y + t->height + 1);
        }
    }

    g->edit_count = (uint16_t)edits_chunk(cx, cz, &g->edits);
    if (g->edit_count) {                 // records are sorted by y: first/last give the range
        int lo = EDIT_REC_Y(g->edits[0]), hi = EDIT_REC_Y(g->edits[g->edit_count - 1]);
        if (lo < g->min_y) g->min_y = (int16_t)lo;
        if (hi > g->max_y) g->max_y = (int16_t)hi;
    }
}

world_layer_t world_layers[LAYER_COUNT];

bool chunkgen_section_maybe_nonempty(const chunkgen_t *g, int sy) {
    for (int i=0; i<LAYER_COUNT; ++i)
        if (world_layers[i].section && world_layers[i].section(g->cx,sy,g->cz,NULL)) return true;
    int y0 = WORLD_MIN_Y + sy * 16;
    return g->max_y >= y0 && g->min_y <= y0 + 15;
}

static uint32_t cell_hash(int x, int y, int z) {
    return hash3(g_world.seed + SALT_ORE, x >> 3, y >> 3, z >> 3);
}

void chunkgen_fill_section(const chunkgen_t *g, int sy, uint16_t *out) {
    memset(out, 0, 4096 * sizeof(uint16_t));
    if (!chunkgen_section_maybe_nonempty(g, sy)) return;
    int y0 = WORLD_MIN_Y + sy * 16;
    int x0 = g->cx * 16, z0 = g->cz * 16;
    uint32_t cells[8];
    for (int k = 0; k < 8; ++k)
        cells[k] = cell_hash(x0 + (k & 1) * 8, y0 + (k >> 2) * 8, z0 + (k & 2) * 4);
    for (int i = 0; i < 256; ++i) {
        if (g->top[i] < 0) continue;
        int x = x0 + (i & 15), z = z0 + (i >> 4);
        column_t c = {g->top[i], g->bot[i], g->biome[i], g->edge[i], g->surface[i],
                      g->base[i], g->water[i], g->patch[i], g->warp[i], g->tex[i],
                      g->lo1[i], g->hi1[i], g->lo2[i], g->hi2[i], g->hang[i]};
        paint(&c, x, z, y0, y0 + 15, out + i, 256, cells + (i >> 3 & 1) + (i >> 6 & 2), 4);
        int above = c.top + 1 - y0;
        if ((unsigned)above < 16)
            out[above * 256 + i] = decor_block(x, z, &c);
    }
    // Paint just the intersecting tree boxes, back to front. Earlier cells
    // take precedence over later ones, then decor. Terrain always wins.
    for (int k = g->tree_count - 1; k >= 0; --k) {
        const tree_t *t = &g->trees[k];
        int lo = max(y0, t->y), hi = min(y0 + 15, t->y + t->height + 1);
        if (lo > hi) continue;
        int r = crown_radius(t->type);
        for (int z = max(0, t->lz - r); z <= min(15, t->lz + r); ++z) {
            for (int x = max(0, t->lx - r); x <= min(15, t->lx + r); ++x) {
                int i = z * 16 + x;
                if (g->top[i] < 0) continue;
                for (int y = max(lo, g->top[i] + 1); y <= hi; ++y) {
                    uint16_t b = tree_at(t, x0+x, y, z0+z, x-t->lx, z-t->lz, g->top[i]);
                    if (b != B_AIR) out[(y - y0) * 256 + i] = b;
                }
            }
        }
    }
    for (int e = 0; e < g->edit_count; e++) {
        uint32_t r = g->edits[e];
        int ly = EDIT_REC_Y(r) - y0;
        if (ly < 0) continue;
        if (ly > 15) break;              // sorted by y
        out[(ly * 16 + EDIT_REC_LZ(r)) * 16 + EDIT_REC_LX(r)] = EDIT_REC_STATE(r);
    }
    for (int i=0; i<LAYER_COUNT; ++i)
        if (world_layers[i].section) world_layers[i].section(g->cx,sy,g->cz,out);
}

// ---------------- single-block access & edits ----------------
static uint16_t generated_block(int32_t x, int32_t y, int32_t z) {
    // Keels stop at y 20 (17 with decoration); allow for spires and crowns above.
    if (y < 16 || y > ISLAND_Y_MAX + 64) return B_AIR;
    candidates_t near;
    candidates(&near, x, z, 1, NULL);
    if (!near.count) return B_AIR;
    column_t c;
    if (!column_at(&near, x, z, &c)) return B_AIR; // crowns stay inside the footprint
    if (y <= c.top) {
        uint16_t b = B_AIR;
        uint32_t h = cell_hash(x, y, z);
        paint(&c, x, z, y, y, &b, 0, &h, 0);
        return b;
    }
    tree_t trees[5];
    int n = trees_at(&near, x, z, 1, trees);
    for (int k = 0; k < n; ++k) {
        uint16_t b = tree_at(&trees[k], x, y, z, -trees[k].lx, -trees[k].lz, c.top);
        if (b != B_AIR) return b;
    }
    return y == c.top + 1 ? decor_block(x, z, &c) : B_AIR;
}

int world_probe_column(int x, int y, int z, uint16_t cells[8], int *top) {
    candidates_t near;
    column_t c;
    memset(cells, 0, 8 * sizeof *cells);
    *top = -1;
    candidates(&near, x, z, 1, NULL);
    const island_t *a = column_at(&near, x, z, &c);
    if (!a) return -1;
    *top = c.top;
    if (y <= c.top) {
        uint32_t hashes[2] = {cell_hash(x, y, z), cell_hash(x, y + 7, z)};
        paint(&c, x, z, y, y + 7, cells, 1, hashes, 1);
    }
    if (y + 7 > c.top) {
        tree_t trees[5];
        int n = trees_at(&near, x, z, 1, trees);
        for (int h = max(y, c.top + 1); h <= y + 7; ++h) {
            for (int k = 0; k < n && !cells[h-y]; ++k)
                cells[h-y] = tree_at(&trees[k], x, h, z, -trees[k].lx, -trees[k].lz, c.top);
            if (!cells[h-y] && h == c.top + 1) cells[h-y] = decor_block(x, z, &c);
        }
    }
    return (int)(a - g_world.islands);
}

// First seed-shuffled spot 6..14 blocks from the landing where three level,
// dry, inland surface columns have two clear blocks above them.
static void place_outcrops(void) {
    for (int i = 1; i < g_world.island_count; ++i) {
        island_t *a = &g_world.islands[i];
        if (!(OUTCROP_BIOMES >> a->biome & 1)) continue;
        uint32_t h = mix32(g_world.seed + (uint32_t)i);
        for (int k = 0; k < 288; ++k) {     // a second pass allows any height and the rim
            int d = 6 + (int)((k + (h >> 8)) % 9), t = (int)(k + h) & 15;
            a->crop_x = (int8_t)(dir[t][0] * d / 16);
            a->crop_z = (int8_t)(dir[t][1] * d / 16);
            int x = a->x + a->crop_x, z = a->z + a->crop_z, top = -1;
            bool ok = true;
            for (int n = 0; n < 3 && ok; ++n) {
                int cx = x + (n == 1), cz = z + (n == 2);
                column_t c;
                ok = surface_at(a, cx, cz, &c);
                if (!ok) break;
                finish_column(i, cx, cz, &c);
                if (top < 0) top = c.top;
                ok = c.top == top && !c.water && c.edge < (k < 144 ? 200 : 240) && (c.patch & 0x80) &&
                     (k >= 144 || (c.top >= a->top && c.top <= a->top + 10)) &&
                     generated_block(cx, top + 1, cz) == B_AIR && generated_block(cx, top + 2, cz) == B_AIR;
            }
            if (ok) break;
            a->crop_x = a->crop_z = 0;
        }
    }
}


uint16_t world_get_block(int32_t x, int32_t y, int32_t z) {
    for (int i=LAYER_COUNT-1; i>=0; --i) {
        if (!world_layers[i].block) continue;
        int b = world_layers[i].block(x,y,z);
        if (b >= 0) return (uint16_t)b;
    }
    int e = edits_get(x, y, z);
    return e >= 0 ? (uint16_t)e : generated_block(x, y, z);
}

bool world_set_block(int32_t x, int32_t y, int32_t z, uint16_t state) {
    if (y < WORLD_MIN_Y || y >= WORLD_MIN_Y + WORLD_HEIGHT) return false;
    if (!edits_in_range(x, y, z)) return false;
    if (generated_block(x, y, z) == state) { edits_remove(x, y, z); return true; }  // back to generated
    return edits_put(x, y, z, state);
}
