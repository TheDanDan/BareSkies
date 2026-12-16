// USB descriptors: one CDC-ACM interface carrying the BareSkies framed link.
#include "tusb.h"
#include "pico/unique_id.h"

#define USB_VID 0x2E8A   // Raspberry Pi
#define USB_PID 0x000A   // Pico SDK CDC

static const tusb_desc_device_t desc_device = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200, .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON, .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE, .idVendor = USB_VID, .idProduct = USB_PID,
    .bcdDevice = 0x0100, .iManufacturer = 1, .iProduct = 2, .iSerialNumber = 3,
    .bNumConfigurations = 1,
};
uint8_t const *tud_descriptor_device_cb(void) { return (uint8_t const *)&desc_device; }

#define CONFIG_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)
static const uint8_t desc_cfg[] = {
    TUD_CONFIG_DESCRIPTOR(1, 2, 0, CONFIG_LEN, 0, 250),
    TUD_CDC_DESCRIPTOR(0, 4, 0x81, 8, 0x02, 0x82, 64),
};
uint8_t const *tud_descriptor_configuration_cb(uint8_t index) { (void)index; return desc_cfg; }

static char serial[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
static const char *strings[] = { (const char[]){ 0x09, 0x04 }, "BareSkies", "BareSkies Server", serial, "BareSkies Link" };

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    static uint16_t d[32];
    (void)langid;
    if (!serial[0]) pico_get_unique_board_id_string(serial, sizeof(serial));
    uint8_t n;
    if (index == 0) { d[1] = 0x0409; n = 1; }
    else {
        if (index >= sizeof(strings) / sizeof(strings[0])) return NULL;
        const char *s = strings[index];
        for (n = 0; s[n] && n < 31; n++) d[1 + n] = (uint8_t)s[n];
    }
    d[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return d;
}
