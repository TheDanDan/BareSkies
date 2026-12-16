#define PICO_FLASH_SIZE_BYTES 65536
#define FLASH_SECTOR_SIZE 4096
#define FLASH_PAGE_SIZE 256
static uint8_t flash[PICO_FLASH_SIZE_BYTES];
#define XIP_BASE ((uintptr_t)flash)
static int erases;
static bool fail_program;
static void flash_range_erase(uint32_t offset, uint32_t n) {
    ++erases;
    memset(flash + offset, 0xff, n);
}
static void flash_range_program(uint32_t offset, const uint8_t *data, uint32_t n) {
    if (!fail_program) memcpy(flash + offset, data, n);
}
