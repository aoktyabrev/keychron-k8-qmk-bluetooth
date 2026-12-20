#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {
    uint32_t boot_max, window_max, first_gap, samples;
    uint64_t sum_ms;
    uint32_t over[4], generation, gpio_edges[5], gpio_samples;
    uint32_t rgb_samples, rgb_max;
    uint64_t rgb_sum;
    uint32_t rgb_unmasked;
} bt_metrics_t;
_Static_assert(sizeof(bt_metrics_t) <= 96, "diagnostic SRAM budget");
/* Scan-gap, GPIO-edge and RGB ISR timing metrics: diagnostic builds only. */
#ifdef K8_BLUETOOTH_DEBUG
void bt_metrics_init(uint32_t now);
uint32_t bt_metrics_scan(uint32_t now, uint8_t pins);
void bt_metrics_reset(void); /* caller masks IRQ; no peripheral/Flash writes */
const bt_metrics_t *bt_metrics_get(void); /* snapshot with IRQ masked on MCU */
void bt_metrics_rgb_mask_observed(bool unmasked);
void bt_metrics_rgb_record(uint16_t start, uint16_t end);
#endif
#if defined(K8_BLUETOOTH_DEBUG) && !defined(K8_BT_HOST_TEST)
#include "hal.h"
#if OSAL_ST_MODE != OSAL_ST_MODE_FREERUNNING
#error "RGB diagnostics require the existing free-running ST counter"
#endif
/* Read-only existing CT16 counter. Resolution 1/OSAL_ST_FREQUENCY;
 * elapsed is modulo 65536 ticks (~349.5ms). No SysTick COUNTFLAG side effects. */
static inline uint16_t bt_metrics_rgb_stamp(void) { return (uint16_t)st_lld_get_counter(); }
#endif
