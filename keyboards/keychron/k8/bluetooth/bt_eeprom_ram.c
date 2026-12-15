/* B1_RAM diagnostics only: QMK settings in SRAM, never in physical Flash.
 * Fresh defaults on every MCU boot. No retention or RGB profile backend.
 * Logical EEPROM addresses are offsets (including NULL == offset 0). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "eeconfig.h"
#if !defined(K8_BT_RAM_EEPROM) || !defined(EEPROM_CUSTOM)
#    error "RAM EEPROM is restricted to the explicit B1_RAM build"
#endif
#define K8_RAM_EEPROM_SIZE 64u
_Static_assert(EECONFIG_SIZE <= K8_RAM_EEPROM_SIZE, "QMK settings exceed RAM EEPROM budget");
static uint8_t ram_settings[K8_RAM_EEPROM_SIZE];

void eeprom_driver_erase(void) { memset(ram_settings, 0, sizeof(ram_settings)); }
void eeprom_driver_init(void) { eeprom_driver_erase(); }
static size_t bounded_length(uintptr_t offset, size_t length) {
    if (offset >= sizeof(ram_settings)) return 0;
    size_t available = sizeof(ram_settings) - offset;
    return length < available ? length : available;
}
void eeprom_read_block(void *buf, const void *addr, size_t len) {
    if (!buf || !len) return;
    memset(buf, 0, len);
    uintptr_t offset = (uintptr_t)addr;
    size_t count = bounded_length(offset, len);
    if (count) memcpy(buf, ram_settings + offset, count);
}
void eeprom_write_block(const void *buf, void *addr, size_t len) {
    if (!buf || !len) return;
    uintptr_t offset = (uintptr_t)addr;
    size_t count = bounded_length(offset, len);
    if (count) memcpy(ram_settings + offset, buf, count);
}
