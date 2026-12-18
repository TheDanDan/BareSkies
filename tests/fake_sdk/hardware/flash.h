#define PICO_FLASH_SIZE_BYTES 65536
#define FLASH_SECTOR_SIZE 4096
#define FLASH_PAGE_SIZE 256
static uint8_t flash[PICO_FLASH_SIZE_BYTES];
#define XIP_BASE ((uintptr_t)flash)
static int erases;
static bool fail_program;
// Power cut: that many more operations complete, the next one does half its job
// and nothing happens after it. -1 never, -2 power already lost.
static int power_ops = -1;
static uint32_t powered(uint32_t n) {
    if (power_ops == -2) return 0;
    if (power_ops < 0) return n;
    if (power_ops--) return n;
    power_ops = -2;
    return n / 2;
}
static void flash_range_erase(uint32_t offset, uint32_t n) {
    ++erases;
    memset(flash + offset, 0xff, powered(n));
}
static void flash_range_program(uint32_t offset, const uint8_t *data, uint32_t n) {
    if (!fail_program) memcpy(flash + offset, data, powered(n));
}
