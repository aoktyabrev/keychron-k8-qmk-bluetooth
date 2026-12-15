/* Fixed-command C1 experiment; never a general raw TX interface. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef K8_BT_C3
#define BT_C1_TRACE_SLOTS 12u /* omit redundant sampled-pin-only events */
#else
#define BT_C1_TRACE_SLOTS 16u
#endif
enum { C1_NEVER, C1_PREPARING, C1_TRANSMITTING, C1_COMPLETE, C1_TIMEOUT, C1_ABORTED, C1_ERROR };
enum { C1_OK, C1_MODE, C1_USB, C1_NOT_READY, C1_DIRECTION, C1_BUS_BUSY, C1_RX_PENDING,
       C1_DEADLINE, C1_FIFO, C1_COLLISION, C1_RESET_DEADLINE, C1_EXTRA_CLOCK, C1_DISABLED, C1_RATE_LIMIT, C1_STACK_MARGIN };
enum { C1_REQUEST=1, C1_FIFO_RESET, C1_PRELOAD, C1_MISO_ON, C1_REQUEST_HIGH,
       C1_PINS, C1_CLOCK, C1_REQUEST_LOW, C1_MISO_OFF, C1_DONE, C1_STOP, C1_RX_READY };
typedef struct {
    uint16_t ticks; /* existing CT16 counter, relative to anchor modulo 65536 */
    uint8_t code, pins;
    uint16_t stat;
    uint8_t value, reserved;
} bt_c1_trace_t;
typedef struct {
    uint32_t request_id, request_ms, terminal_ms, attempt_ms, rejected;
    uint16_t anchor_ticks, trace_dropped;
    uint8_t status, reason, queued, clocked, trace_count, last_reject;
} bt_c1_diag_t;
_Static_assert(sizeof(bt_c1_trace_t)==8, "C1 trace SRAM budget");
_Static_assert(sizeof(bt_c1_diag_t)==32, "C1 metadata SRAM budget");
/* Calls are foreground-only; accessors briefly mask IRQ to obtain a coherent copy. */
bool bt_spi_c1_request(uint32_t now, bool usb_active, bool parser_empty, bool rgb_off);
void bt_spi_c1_task(uint32_t now, bool usb_active);
void bt_spi_c1_diag(bt_c1_diag_t *out);
bool bt_spi_c1_trace(uint8_t index, bt_c1_trace_t *out);
uint8_t bt_spi_c1_irq_mask(void);
