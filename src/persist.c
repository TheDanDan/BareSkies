#include <string.h>
#include <stddef.h>
#include "persist.h"
#include "world.h"
#include "edits.h"
#include "game.h"
#include "net.h"

#define SAVE_DEBOUNCE_MS  10000
#define SAVE_MAX_DELAY_MS 300000
#define SAVE_FAILURE_LIMIT 5

static bool     s_dirty;
static unsigned s_failures;
static uint32_t s_last_failure;
static uint32_t s_dirty_since, s_last_edit, s_serial;
static bool     s_urgent;
static uint32_t s_saved_at;

uint32_t persist_crc32(uint32_t crc, const void *data, uint32_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t c = ~crc;
    while (len--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}

uint32_t persist_header_crc(const persist_hdr_t *h) {
    return persist_crc32(0, h, offsetof(persist_hdr_t, crc));
}

static bool s_any_seed;   // while loading at boot: adopt the saved world's seed

bool persist_compatible(const persist_hdr_t *h) {
    return h->magic == PERSIST_MAGIC && h->version == PERSIST_VERSION &&
           (s_any_seed || h->seed == g_world.seed) && h->gen_ver == WORLDGEN_VERSION &&
           h->game_len == sizeof g_game &&
           h->dir_n <= EDIT_MAX_CHUNKS && h->rec_n <= EDIT_MAX_RECORDS;
}

bool persist_read_only(void) { return s_failures >= SAVE_FAILURE_LIMIT; }

bool persist_load(uint32_t *seed_out, uint8_t *phase_out) {
    s_dirty = s_urgent = false;
    s_serial = s_failures = 0;
    persist_hdr_t h;
    edits_clear();
    s_any_seed = true;
    bool found = persist_backend_read(&h, g_edit_dir, sizeof(g_edit_dir), g_edit_rec, sizeof(g_edit_rec),
                                      &g_game, sizeof g_game);
    s_any_seed = false;
    if (!found) { memset(&g_game, 0, sizeof g_game); return false; }
    s_serial = h.serial;
    g_edit_dir_n = h.dir_n;
    g_edit_rec_n = h.rec_n;
    if (!edits_valid()) {
        edits_clear();
        memset(&g_game, 0, sizeof g_game);
        LOG("[persist] save failed validation\n");
        return false;
    }
    *seed_out = h.seed;
    memcpy(phase_out, h.phase, sizeof h.phase);
    LOG("[persist] loaded world %lu with %d edits\n", (unsigned long)h.seed, g_edit_rec_n);
    return true;
}

bool persist_save(void) {
    if (persist_read_only()) return false;
    if (persist_presave) persist_presave();
    persist_hdr_t h = {0};
    uint32_t na = (uint32_t)g_edit_dir_n * sizeof(edit_chunk_t);
    uint32_t nb = (uint32_t)g_edit_rec_n * sizeof(uint32_t);
    h.magic = PERSIST_MAGIC;
    h.version = PERSIST_VERSION;
    h.dir_n = (uint16_t)g_edit_dir_n;
    h.rec_n = (uint16_t)g_edit_rec_n;
    h.gen_ver = WORLDGEN_VERSION;
    h.seed = g_world.seed;
    h.serial = ++s_serial;
    h.game_len = sizeof g_game;
    memcpy(h.phase, g_world.phase, sizeof h.phase);
    h.crc = persist_crc32(persist_crc32(persist_header_crc(&h), g_edit_dir, na), g_edit_rec, nb);
    h.crc = persist_crc32(h.crc, &g_game, sizeof g_game);
    uint32_t t = net_millis();
    bool ok = persist_backend_write(&h, g_edit_dir, na, g_edit_rec, nb, &g_game, sizeof g_game);
    LOG("[persist] saved %d edits in %lu ms%s\n", g_edit_rec_n,
        (unsigned long)(net_millis() - t), ok ? "" : " (FAILED)");
    if (ok) {
        s_dirty = s_urgent = false;
        s_saved_at = t;
        s_failures = 0;
    } else {
        s_last_failure = net_millis();
        ++s_failures;
        if (persist_read_only()) LOG("[persist] repeated failures, world read-only until restart\n");
    }
    return ok;
}

void persist_mark_dirty(void) {
    uint32_t now = net_millis();
    if (!s_dirty) { s_dirty = true; s_dirty_since = now; }
    s_last_edit = now;
}

void persist_request(void) {
    persist_mark_dirty();
    s_urgent = true;
}

bool persist_prepare(void) {
    if (!s_dirty || s_failures) return false;
    return persist_backend_prepare((uint32_t)(sizeof(persist_hdr_t) + sizeof g_game) +
                                   (uint32_t)(g_edit_dir_n + g_edit_rec_n) * 4u);
}

void persist_poll(uint32_t now) {
    if (!s_dirty || persist_read_only()) return;
    if (s_failures) {
        if (now - s_last_failure >= (10000u << (s_failures - 1))) persist_save();
        return;
    }
    // Urgent saves keep the debounce spacing, so rejoining in a loop can't wear flash faster.
    if (now - s_last_edit >= SAVE_DEBOUNCE_MS || now - s_dirty_since >= SAVE_MAX_DELAY_MS ||
        (s_urgent && now - s_saved_at >= SAVE_DEBOUNCE_MS))
        persist_save();
}
