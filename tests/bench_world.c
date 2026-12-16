// gcc -O2 -Iinclude tests/bench_world.c src/{world,edits,mcbuf,deflate}.c -o bench
#include <stdio.h>
#include <time.h>
#include "../src/chunk.c"

bool net_send(int conn, const void *data, int len) {
    (void)conn; (void)data; (void)len;
    return true;
}
uint32_t net_micros(void) { return 0; }

static void generate_view(void) {
    for (int z = -4; z <= 4; ++z)
        for (int x = -4; x <= 4; ++x) {
            chunkgen_prepare(&s_gen, x, z);
            for (int sy = 0; sy < WORLD_SECTIONS; ++sy)
                if (chunkgen_section_maybe_nonempty(&s_gen, sy))
                    chunkgen_fill_section(&s_gen, sy, s_sec);
        }
}

int main(void) {
    world_init(WORLD_SEED);
    generate_view();
    for (int trial = 0; trial < 5; ++trial) {
        clock_t start = clock();
        for (int n = 0; n < 500; ++n) generate_view();
        printf("%.3f ms per 81 chunks\n", (clock() - start) * 1000.0 / CLOCKS_PER_SEC / 500);
    }
    // Count real non-air sections and bytes with the production packet writer.
    for (int batch = 0; batch < 2; ++batch) {
        int views = batch ? 100 : 1;
        int occupied = 0, sections = 0, two = 0, raw = 0, wire = 0;
        for (int seed = 0; seed < views; ++seed) {
            world_init(batch ? (uint32_t)seed : WORLD_SEED);
            for (int z = -4; z <= 4; ++z)
                for (int x = -4; x <= 4; ++x) {
                    g_chunk_stats.bytes = 0;
                    if (!chunk_send(0, x, z, false)) return 1;
                    raw += g_chunk_stats.bytes;
                    g_chunk_stats.bytes = 0;
                    if (!chunk_send(0, x, z, true)) return 1;
                    wire += g_chunk_stats.bytes;
                    int count = 0;
                    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) count += s_meta[sy].count != 0;
                    occupied += count != 0;
                    two += count == 2;
                    sections += count;
                }
        }
        printf("%d views: %d occupied, %d two-section, %d sections, %d raw, %d wire bytes\n",
               views, occupied, two, sections, raw, wire);
    }
}
