// Export the production column sampler for preview_islands.py.
#include <stdio.h>
#include <stdlib.h>
#include "world.h"

int main(int argc, char **argv) {
    world_init(argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 0) : WORLD_SEED);
    printf("%u\n", g_world.seed);
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        printf("island %d %d %d %d %d %d\n", i, a->x, a->z, a->top, a->biome, a->shape);
        for (int cz = (a->z - a->reach) >> 4; cz <= (a->z + a->reach) >> 4; ++cz) {
            for (int cx = (a->x - a->reach) >> 4; cx <= (a->x + a->reach) >> 4; ++cx) {
                chunkgen_t g;
                chunkgen_prepare(&g, cx, cz);
                for (int k = 0; k < 256; ++k) {
                    if (g.top[k] < 0 || g.biome[k] != a->biome) continue;
                    printf("%d %d %d %d\n", cx * 16 + (k & 15), cz * 16 + (k >> 4),
                           g.top[k] - a->top, g.water[k]);
                }
            }
        }
    }
    return 0;
}
