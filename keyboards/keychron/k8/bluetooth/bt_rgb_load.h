#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { LOAD_ACTIVE=1, LOAD_TX=2, LOAD_FIRST_RX=4, LOAD_CANDIDATE=8, LOAD_WINDOW=16, LOAD_ABORTED=32, LOAD_CHANGED=64 };
void bt_load_rgb_begin(void); /* RGB IRQ: no locks */
void bt_load_rgb_end(bool lit); /* nonzero PWM row, not measured light output */
void bt_load_spi_irq(void); /* SPI IRQ: RGB callback active, possibly suspended by USB */
void bt_load_tx_done(void);
void bt_load_first_rx(void);
void bt_load_openrgb_update(uint8_t leds); /* foreground, only after successful commit */
void bt_load_start(uint32_t now,uint8_t mode,bool enabled);
void bt_load_candidate(uint8_t mode,bool enabled);
void bt_load_task(uint32_t now,uint8_t mode,bool enabled,bool usb,bool bt);
void bt_load_page(uint8_t page,uint32_t out[5]); /* foreground: at most five words copied under IRQ mask */
