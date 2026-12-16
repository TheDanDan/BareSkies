// Runs in an isolated CTest directory. Exercise real replacement, then
// simulate failure at the OS call and verify that the last save survives.
#include <stdlib.h>
#include <stdio.h>
#include "world.h"
#include "edits.h"
#include "persist.h"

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
int main(void) {
    g_world.seed = WORLD_SEED;
    CHECK(persist_save());
    g_world.phase[2] = 1;
    CHECK(edits_put(3, 5, 7, 9) && persist_save());
    fail = true;
    g_world.phase[2] = 0;
    CHECK(!persist_save());
    CHECK(persist_load() && g_world.phase[2] && edits_get(3, 5, 7) == 9);
    ++g_world.seed;
    CHECK(!persist_load());
    return 0;
}
