#include <string.h>
// Runs in an isolated CTest directory. Exercise real replacement, then
// simulate failure at the OS call and verify that the last save survives.
#include <stdlib.h>
#include <stdio.h>
#include "world.h"
#include "edits.h"
#include "persist.h"
#include "game.h"

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
static bool fail;
static BOOL replace_file(const char *src, const char *dst, DWORD flags) {
    return !fail && flags == MOVEFILE_REPLACE_EXISTING && MoveFileExA(src, dst, flags);
}
#define MoveFileExA replace_file
#else
static bool fail;
static int replace_file(const char *src, const char *dst) {
    return fail ? -1 : rename(src, dst);
}
#define rename replace_file
#endif
#include "../src/net_sock.c"

void server_on_open(int c) {}
void server_on_close(int c) {}
void server_on_data(int c, const uint8_t *p, int n) {}
world_t g_world;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

static bool load(void) {   // boot-style load: adopt the saved world's seed and phases
    uint32_t s; uint8_t ph[sizeof g_world.phase];
    if (!persist_load(&s, ph)) return false;
    g_world.seed = s; memcpy(g_world.phase, ph, sizeof ph);
    return true;
}

int main(void) {
    g_world.seed = WORLD_SEED;
    CHECK(persist_save());
    g_world.phase[2] = 1;
    CHECK(edits_put(3, 5, 7, 9) && persist_save());
    fail = true;
    g_world.phase[2] = 0;
    CHECK(!persist_save());
    CHECK(load() && g_world.phase[2] && edits_get(3, 5, 7) == 9);
    // Players, containers and story ride in the same image.
    g_game.story.voices = 5;
    g_game.chests[3].slots[2] = (stack_t){I_APPLE, 7};
    g_game.furnaces[15].cook = 123;
    strcpy(g_game.players[7].name, "Saved");
    g_game.players[7].slots[INV_ARMOR] = (stack_t){I_BELL, 1};
    fail = false;
    CHECK(persist_save());
    const game_t saved = g_game;
    memset(&g_game, 0xA5, sizeof g_game);
    CHECK(load() && !memcmp(&g_game, &saved, sizeof g_game) && edits_get(3, 5, 7) == 9);
    // A truncated image is rejected whole: no half-loaded state.
    FILE *f = fopen("world.bin", "rb");
    CHECK(f);
    static char image[65536];
    size_t n = fread(image, 1, sizeof image, f);
    fclose(f);
    CHECK(n > sizeof(persist_hdr_t) + sizeof g_game && n < sizeof image);
    f = fopen("world.bin", "wb");
    CHECK(f && fwrite(image, 1, n - 1, f) == n - 1);
    fclose(f);
    static const game_t empty;
    CHECK(!load() && !memcmp(&g_game, &empty, sizeof g_game) && !edits_count());
    CHECK(persist_save());
    CHECK(edits_put(3, 5, 7, 9) && persist_save());
    // A different running seed doesn't matter at boot: the saved world (and its seed) is adopted.
    ++g_world.seed;
    CHECK(load() && g_world.seed == WORLD_SEED);
    return 0;
}
