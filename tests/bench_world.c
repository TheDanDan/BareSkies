// gcc -O2 -Iinclude tests/bench_world.c src/{world,edits,mcbuf,deflate}.c -o bench
#include <stdio.h>
#include <time.h>
#include "../src/chunk.c"

bool net_send(int conn, const void *data, int len) {
    (void)conn; (void)data; (void)len;
    return true;
}
uint32_t net_micros(void) { return 0; }

static void generate_view(int cx, int cz) {
    for (int z = -VIEW_RADIUS; z <= VIEW_RADIUS; ++z)
        for (int x = -VIEW_RADIUS; x <= VIEW_RADIUS; ++x) {
            chunkgen_prepare(&s_gen, cx + x, cz + z);
            for (int sy = 0; sy < WORLD_SECTIONS; ++sy)
                if (chunkgen_section_maybe_nonempty(&s_gen, sy))
                    chunkgen_fill_section(&s_gen, sy, s_sec);
        }
}

int main(void) {
    const int chunks = (2 * VIEW_RADIUS + 1) * (2 * VIEW_RADIUS + 1);
    world_init(WORLD_SEED);
    generate_view(0, 0);
    for (int trial = 0; trial < 5; ++trial) {
        clock_t start = clock();
        for (int n = 0; n < 500; ++n) generate_view(0, 0);
        printf("%.3f ms per %d chunks\n", (clock() - start) * 1000.0 / CLOCKS_PER_SEC / 500, chunks);
    }
    // Time the same operation across seeds, excluding layout and serialization.
    clock_t elapsed = 0;
    for (int seed = 0; seed < 100; ++seed) {
        world_init(seed);
        clock_t start = clock();
        for (int n = 0; n < 100; ++n) generate_view(0, 0);
        elapsed += clock() - start;
    }
    printf("%.4f ms per %d chunks (mean over 100 seeds)\n",
           elapsed * 1000.0 / CLOCKS_PER_SEC / 10000, chunks);
    // Count real non-air sections and bytes with the production packet writer.
    for (int batch = 0; batch < 2; ++batch) {
        int views = batch ? 100 : 1;
        int occupied = 0, sections = 0, two = 0, raw = 0, wire = 0, wide = 0;
        for (int seed = 0; seed < views; ++seed) {
            world_init(batch ? (uint32_t)seed : WORLD_SEED);
            for (int z = -VIEW_RADIUS; z <= VIEW_RADIUS; ++z)
                for (int x = -VIEW_RADIUS; x <= VIEW_RADIUS; ++x) {
                    g_chunk_stats.bytes = 0;
                    if (!chunk_send(0, x, z, false)) return 1;
                    raw += g_chunk_stats.bytes;
                    g_chunk_stats.bytes = 0;
                    if (!chunk_send(0, x, z, true)) return 1;
                    wire += g_chunk_stats.bytes;
                    int count = 0;
                    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) {
                        count += s_meta[sy].count != 0;
                        wide += s_meta[sy].count != 0 && s_meta[sy].pal_len > 16;
                    }
                    occupied += count != 0;
                    two += count == 2;
                    sections += count;
                }
        }
        printf("%d views: %d occupied, %d two-section, %d sections (%d over 16 palette entries), "
               "%d raw, %d wire bytes\n", views, occupied, two, sections, wide, raw, wire);
    }
    // Spawn is a forest ridge. Also measure views centred on the two
    // guaranteed tall islands, using the same seeds and generation loop.
    const int tall[] = { BIOME_BADLANDS, BIOME_ICE_SPIKES };
    for (int i = 0; i < 2; ++i) {
        elapsed = 0;
        int sections = 0, wire = 0;
        for (int seed = 0; seed < 100; ++seed) {
            world_init(seed);
            int j = 0;
            while (j < g_world.island_count && g_world.islands[j].biome != tall[i]) ++j;
            if (j == g_world.island_count) j = 0; // not every world has every type
            int cx = g_world.islands[j].x >> 4, cz = g_world.islands[j].z >> 4;
            clock_t start = clock();
            for (int n = 0; n < 20; ++n) generate_view(cx, cz);
            elapsed += clock() - start;
            for (int z = -VIEW_RADIUS; z <= VIEW_RADIUS; ++z)
                for (int x = -VIEW_RADIUS; x <= VIEW_RADIUS; ++x) {
                    g_chunk_stats.bytes = 0;
                    if (!chunk_send(0, cx + x, cz + z, true)) return 1;
                    wire += g_chunk_stats.bytes;
                    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) sections += s_meta[sy].count != 0;
                }
        }
        printf("%s: %.4f ms, %.2f sections, %.2f wire bytes per view (100 seeds)\n",
               i ? "ice spikes" : "badlands", elapsed * 1000.0 / CLOCKS_PER_SEC / 2000,
               sections / 100.0, wire / 100.0);
    }
}
