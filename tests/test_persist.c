#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "world.h"
#include "edits.h"
#include "game.h"
#include "../pico/persist_flash.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)
world_t g_world;
static uint32_t now;
uint32_t net_millis(void) { return now; }
void log_printf(const char *fmt, ...) {}

static void advance(uint32_t ms) {
    now += ms;
    persist_poll(now);
}


static bool load(void) {   // boot-style load: adopt the saved world's seed and phases
    uint32_t s; uint8_t ph[sizeof g_world.phase];
    if (!persist_load(&s, ph)) return false;
    g_world.seed = s; memcpy(g_world.phase, ph, sizeof ph);
    return true;
}

int main(void) {
    g_world.seed = WORLD_SEED;
    CHECK(!load());
    g_world.phase[12] = 1;
    CHECK(edits_put(1, 15, 3, 5));
    now = UINT32_MAX - 5000;
    persist_mark_dirty();
    advance(9999);
    CHECK(!erases);
    advance(1);
    CHECK(erases == 1);
    g_world.phase[12] = 0;
    CHECK(load() && g_world.phase[12] && edits_get(1, 15, 3) == 5);
    for (int i = 0; i < 60; ++i) {
        CHECK(erases == 1);
        persist_mark_dirty();
        advance(5000);
    }
    CHECK(erases == 2 && newest_slot() == 1);
    // Newer slot from different firmware (generator version) must not mask the old one.
    persist_hdr_t h;
    memcpy(&h, slot_ptr(1), sizeof h);
    for (int i = 1; i < 2; ++i) {
        persist_hdr_t other = h;
        ++other.gen_ver;
        other.crc = persist_crc32(persist_header_crc(&other), slot_ptr(1) + sizeof h, 8 + sizeof g_game);
        memcpy(flash + SLOT_SIZE, &other, sizeof other);
        CHECK(load() && newest_slot() == 0);
        CHECK(persist_save() && slot_serial(0) == 1 && newest_slot() == 1);
    }
    flash[SLOT_SIZE + offsetof(persist_hdr_t, serial)] ^= 0x40;
    CHECK(slot_serial(1) < 0 && load());
    flash[offsetof(persist_hdr_t, phase)] ^= 1;
    CHECK(!load());
    fail_program = true;
    persist_mark_dirty();
    int before = erases;
    advance(10000);
    for (int i = 0; i < 4; ++i) {
        persist_mark_dirty();
        advance((10000u << i) - 1);
        CHECK(erases == before + 1 + i && !persist_read_only());
        advance(1);
    }
    CHECK(erases == before + 5 && persist_read_only());
    fail_program = false;
    advance(600000);
    CHECK(!persist_save() && erases == before + 5);
    return 0;
}
