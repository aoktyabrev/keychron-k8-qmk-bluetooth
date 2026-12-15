#pragma once
#include "bt_transport.h"
typedef struct {
    uint32_t irq, rx_bytes, tx_bytes, tx_complete, fifo_errors, ring_overflow, direction_errors, resets, reset_timeouts;
} bt_spi_stats_t;
void bt_spi_init(uint32_t now);
void bt_spi_task(uint32_t now);
void bt_spi_reinit(uint32_t now);
void bt_spi_off(void);
bool bt_spi_take(uint16_t *entry); /* bit8 = new observed RX direction; bit9 = RX ended */
void bt_spi_stats(bt_spi_stats_t *);
uint8_t bt_spi_phase(void);
uint8_t bt_spi_pins(void);
void bt_spi_registers(uint32_t out[6]);
extern const bt_hw_ops_t bt_spi_ops;
#ifdef K8_PROFILE_STORAGE
bool bt_spi_storage_idle(void); /* caller holds the existing foreground lock */
void bt_spi_storage_defer_recovery(void);
#endif

#ifdef K8_BT_DIAGNOSTICS_V2
void bt_spi_clear_stats(void);
#endif
