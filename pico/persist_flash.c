// Flash backend: two 32 KB slots in the last 64 KB of flash. A save goes to the slot not
// holding the newest valid image, so a torn write (power loss) fails its CRC and the
// previous save is used. Pages are assembled 256 B at a time (no sector-sized buffer).
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "tusb.h"
#include "persist.h"

#define REGION_SIZE   (64 * 1024)
#define SLOT_SIZE     (REGION_SIZE / 2)
// A development bot must never load or overwrite the playable save.
#ifdef BARESKIES_TEST_COMMANDS
#define REGION_OFFSET (PICO_FLASH_SIZE_BYTES - 2 * REGION_SIZE)
#else
#define REGION_OFFSET (PICO_FLASH_SIZE_BYTES - REGION_SIZE)
#endif

static const uint8_t *slot_ptr(int s) { return (const uint8_t *)(XIP_BASE + REGION_OFFSET + s * SLOT_SIZE); }

// Returns the slot's serial if valid, else -1 (as int64 to keep 0..2^32-1 usable).
static int64_t slot_serial(int s) {
    persist_hdr_t h;
    memcpy(&h, slot_ptr(s), sizeof(h));
    uint32_t len = (uint32_t)h.dir_n * 4u + (uint32_t)h.rec_n * 4u;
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

bool persist_backend_write(const persist_hdr_t *h, const void *a, uint32_t na, const void *b, uint32_t nb) {
    uint32_t total = sizeof(*h) + na + nb;
    if (total > SLOT_SIZE) return false;
    int cur = newest_slot();
    int slot = cur == 0 ? 1 : 0;
    uint32_t base = REGION_OFFSET + (uint32_t)slot * SLOT_SIZE;
    const uint8_t *seg[3] = { (const uint8_t *)h, (const uint8_t *)a, (const uint8_t *)b };
    uint32_t len[3] = { sizeof(*h), na, nb };
    int si = 0; uint32_t so = 0;
    static uint8_t page[FLASH_PAGE_SIZE];
    for (uint32_t off = 0; off < total; off += FLASH_PAGE_SIZE) {
        if (off % FLASH_SECTOR_SIZE == 0) {
            uint32_t ints = save_and_disable_interrupts();
            flash_range_erase(base + off, FLASH_SECTOR_SIZE);
            restore_interrupts(ints);
            tud_task();
        }
        memset(page, 0xFF, sizeof(page));
        for (uint32_t i = 0; i < FLASH_PAGE_SIZE && si < 3; ) {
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
    return slot_serial(slot) == (int64_t)h->serial;   // read back + CRC
}

bool persist_backend_read(persist_hdr_t *h, void *a, uint32_t max_a, void *b, uint32_t max_b) {
    int s = newest_slot();
    if (s < 0) return false;
    memcpy(h, slot_ptr(s), sizeof(*h));
    uint32_t na = (uint32_t)h->dir_n * 4u, nb = (uint32_t)h->rec_n * 4u;
    if (na > max_a || nb > max_b) return false;
    memcpy(a, slot_ptr(s) + sizeof(*h), na);
    memcpy(b, slot_ptr(s) + sizeof(*h) + na, nb);
    return true;
}
