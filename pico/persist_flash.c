// Flash backend: the world image lives in the last 64 KB of flash.
// Each 4 KB sector is erased+programmed with interrupts off (~45 ms), with USB
// serviced between sectors so the host link stays healthy.
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "tusb.h"
#include "persist.h"

#define REGION_SIZE   (64 * 1024)
#define REGION_OFFSET (PICO_FLASH_SIZE_BYTES - REGION_SIZE)

static uint8_t s_sector[FLASH_SECTOR_SIZE];

bool persist_backend_write(const persist_hdr_t *h, const void *entries, uint32_t len) {
    uint32_t total = sizeof(*h) + len;
    if (total > REGION_SIZE) return false;
    const uint8_t *src = (const uint8_t *)entries;
    for (uint32_t off = 0; off < total; off += FLASH_SECTOR_SIZE) {
        memset(s_sector, 0xFF, sizeof(s_sector));
        for (uint32_t i = 0; i < FLASH_SECTOR_SIZE && off + i < total; i++) {
            uint32_t pos = off + i;
            s_sector[i] = pos < sizeof(*h) ? ((const uint8_t *)h)[pos] : src[pos - sizeof(*h)];
        }
        uint32_t ints = save_and_disable_interrupts();
        flash_range_erase(REGION_OFFSET + off, FLASH_SECTOR_SIZE);
        flash_range_program(REGION_OFFSET + off, s_sector, FLASH_SECTOR_SIZE);
        restore_interrupts(ints);
        tud_task();
    }
    // Verify.
    const uint8_t *flash = (const uint8_t *)(XIP_BASE + REGION_OFFSET);
    return memcmp(flash, h, sizeof(*h)) == 0 && memcmp(flash + sizeof(*h), entries, len) == 0;
}

bool persist_backend_read(persist_hdr_t *h, void *entries, uint32_t max_len) {
    const uint8_t *flash = (const uint8_t *)(XIP_BASE + REGION_OFFSET);
    memcpy(h, flash, sizeof(*h));
    if (h->magic != PERSIST_MAGIC) return false;
    uint32_t len = (uint32_t)h->count * 8u;
    if (len > max_len || sizeof(*h) + len > REGION_SIZE) return false;
    memcpy(entries, flash + sizeof(*h), len);
    return true;
}
