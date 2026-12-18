// Flash backend: two 32 KB slots in the last 64 KB of flash. A save goes to the slot not
// holding the newest valid image, so a torn write (power loss) fails its CRC and the
// previous save is used. Pages are assembled 256 B at a time (no sector-sized buffer).
// While a save is pending the spare slot is erased a sector at a time, so the save
// itself mostly only programs.
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "tusb.h"
#include "persist.h"
#include "game.h"

#define REGION_SIZE   (64 * 1024)
#define SLOT_SIZE     (REGION_SIZE / 2)
// A development bot must never load or overwrite the playable save.
#if defined(BARESKIES_TEST_COMMANDS) && defined(PLATFORM_PICO)
#define REGION_OFFSET (PICO_FLASH_SIZE_BYTES - 2 * REGION_SIZE)
#else
#define REGION_OFFSET (PICO_FLASH_SIZE_BYTES - REGION_SIZE)
#endif
// Largest image: header, a full edit store and the game state.
_Static_assert(sizeof(persist_hdr_t) + (EDIT_MAX_CHUNKS + EDIT_MAX_RECORDS) * 4 + sizeof(game_t)
               <= SLOT_SIZE, "save does not fit a flash slot");

static int8_t  s_spare = -1;  // slot not holding the newest image
static uint8_t s_erased;      // its sectors erased since boot, a bit each

static const uint8_t *slot_ptr(int s) { return (const uint8_t *)(XIP_BASE + REGION_OFFSET + s * SLOT_SIZE); }

// Returns the slot's serial if valid, else -1 (as int64 to keep 0..2^32-1 usable).
static int64_t slot_serial(int s) {
    persist_hdr_t h;
    memcpy(&h, slot_ptr(s), sizeof(h));
    uint32_t len = (uint32_t)h.dir_n * 4u + (uint32_t)h.rec_n * 4u + h.game_len;
    if (!persist_compatible(&h) || sizeof(h) + len > SLOT_SIZE) return -1;
    if (persist_crc32(persist_header_crc(&h), slot_ptr(s) + sizeof(h), len) != h.crc) return -1;
    return h.serial;
}

static int newest_slot(void) {
    int64_t a = slot_serial(0), b = slot_serial(1);
    if (a < 0 && b < 0) return -1;
    if (a < 0) return 1;
    if (b < 0) return 0;
    return (int32_t)(b - a) > 0 ? 1 : 0;
}

static void erase_sector(int slot, uint32_t off) {
    uint32_t ints = save_and_disable_interrupts();
    flash_range_erase(REGION_OFFSET + (uint32_t)slot * SLOT_SIZE + off, FLASH_SECTOR_SIZE);
    restore_interrupts(ints);
    tud_task();
}

bool persist_backend_prepare(uint32_t len) {
    if (s_spare < 0) return false;
    for (uint32_t i = 0; i * FLASH_SECTOR_SIZE < len && i < SLOT_SIZE / FLASH_SECTOR_SIZE; ++i)
        if (!(s_erased >> i & 1)) {
            erase_sector(s_spare, i * FLASH_SECTOR_SIZE);
            s_erased |= (uint8_t)(1u << i);
            return true;
        }
    return false;
}

bool persist_backend_write(const persist_hdr_t *h, const void *a, uint32_t na, const void *b, uint32_t nb,
                           const void *g, uint32_t ng) {
    uint32_t total = sizeof(*h) + na + nb + ng;
    if (total > SLOT_SIZE) return false;
    int cur = newest_slot();
    int slot = cur == 0 ? 1 : 0;
    uint8_t erased = slot == s_spare ? s_erased : 0;
    s_spare = (int8_t)slot;
    s_erased = 0;   // about to be programmed
    uint32_t base = REGION_OFFSET + (uint32_t)slot * SLOT_SIZE;
    const uint8_t *seg[4] = { (const uint8_t *)h, (const uint8_t *)a, (const uint8_t *)b,
                              (const uint8_t *)g };
    uint32_t len[4] = { sizeof(*h), na, nb, ng };
    int si = 0; uint32_t so = 0;
    static uint8_t page[FLASH_PAGE_SIZE];
    for (uint32_t off = 0; off < total; off += FLASH_PAGE_SIZE) {
        if (off % FLASH_SECTOR_SIZE == 0 && !(erased >> (off / FLASH_SECTOR_SIZE) & 1))
            erase_sector(slot, off);
        memset(page, 0xFF, sizeof(page));
        for (uint32_t i = 0; i < FLASH_PAGE_SIZE && si < 4; ) {
            if (so >= len[si]) { si++; so = 0; continue; }
            uint32_t n = len[si] - so;
            if (n > FLASH_PAGE_SIZE - i) n = FLASH_PAGE_SIZE - i;
            memcpy(page + i, seg[si] + so, n);
            i += n; so += n;
        }
        uint32_t ints = save_and_disable_interrupts();
        flash_range_program(base + off, page, FLASH_PAGE_SIZE);
        restore_interrupts(ints);
    }
    bool ok = slot_serial(slot) == (int64_t)h->serial;   // read back + CRC
    if (ok) s_spare = (int8_t)(slot ^ 1);
    return ok;
}

bool persist_backend_read(persist_hdr_t *h, void *a, uint32_t max_a, void *b, uint32_t max_b,
                          void *g, uint32_t ng) {
    int s = newest_slot();
    s_spare = s == 0 ? 1 : 0;
    s_erased = 0;
    if (s < 0) return false;
    memcpy(h, slot_ptr(s), sizeof(*h));
    uint32_t na = (uint32_t)h->dir_n * 4u, nb = (uint32_t)h->rec_n * 4u;
    if (na > max_a || nb > max_b || h->game_len != ng) return false;
    memcpy(a, slot_ptr(s) + sizeof(*h), na);
    memcpy(b, slot_ptr(s) + sizeof(*h) + na, nb);
    memcpy(g, slot_ptr(s) + sizeof(*h) + na + nb, ng);
    return true;
}
