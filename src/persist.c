#include <string.h>
#include "persist.h"
#include "world.h"
#include "net.h"

#define SAVE_DEBOUNCE_MS 5000
#define SAVE_MAX_DELAY_MS 30000

static bool     s_dirty;
static uint32_t s_dirty_since, s_last_edit;

uint32_t persist_crc32(const void *data, uint32_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t c = 0xFFFFFFFFu;
    while (len--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}

bool persist_load(void) {
    persist_hdr_t h;
    if (!persist_backend_read(&h, g_changes, sizeof(g_changes))) return false;
    uint32_t len = (uint32_t)h.count * sizeof(block_change_t);
    if (h.magic != PERSIST_MAGIC || h.version != PERSIST_VERSION || h.count > MAX_BLOCK_CHANGES ||
        h.seed != g_world.seed || persist_crc32(g_changes, len) != h.crc) {
        g_change_count = 0;
        return false;
    }
    g_change_count = h.count;
    LOG("[persist] loaded %d edits\n", g_change_count);
    return true;
}

bool persist_save(void) {
    persist_hdr_t h;
    uint32_t len = (uint32_t)g_change_count * sizeof(block_change_t);
    h.magic = PERSIST_MAGIC;
    h.version = PERSIST_VERSION;
    h.count = (uint16_t)g_change_count;
    h.seed = g_world.seed;
    h.crc = persist_crc32(g_changes, len);
    uint32_t t = net_millis();
    bool ok = persist_backend_write(&h, g_changes, len);
    LOG("[persist] saved %d edits in %lu ms%s\n", g_change_count,
        (unsigned long)(net_millis() - t), ok ? "" : " (FAILED)");
    if (ok) s_dirty = false;
    return ok;
}

void persist_mark_dirty(void) {
    uint32_t now = net_millis();
    if (!s_dirty) { s_dirty = true; s_dirty_since = now; }
    s_last_edit = now;
}

void persist_poll(uint32_t now) {
    if (!s_dirty) return;
    if (now - s_last_edit >= SAVE_DEBOUNCE_MS || now - s_dirty_since >= SAVE_MAX_DELAY_MS)
        persist_save();
}
