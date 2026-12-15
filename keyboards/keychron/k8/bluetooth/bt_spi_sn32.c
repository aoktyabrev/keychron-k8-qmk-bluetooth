/* SN32F248BF only. Stock 0x4FF0, 0x5EAC, 0x48DC; UM v2.4 pp104,109-112.
 * No RTOS calls in priority-0 SPI ISR; foreground critical sections use PRIMASK.
 * No watchdog/power/reset GPIO and no Flash controller accesses. */
#include "bt_spi_sn32.h"
#include <string.h>
#if defined(K8_BT_HOST_TEST)
#    include "bt_hal.h"
#else
#    include "hal.h"
#    include "ch.h"
#    define SPI_READ(r) (SN_SPI0->r)
#    define SPI_WRITE(r,v) (SN_SPI0->r = (v))
#endif
#if defined(K8_BT_C3) || defined(K8_BT_FUNCTIONAL)
#include "bt_stack_probe.h"
#endif
#ifdef K8_BT_RGB_TX_LOAD
#include "bt_rgb_load.h"
#endif
#ifdef K8_BT_C1
#    include "bt_c1.h"
#    if K8_BLUETOOTH_STAGE != 2
#        error "C1 must retain RX-only stage 2 routing and generic TX gate"
#    endif
#endif

#define SPI_EN 1u
#define FIFO_RESET 0xC0u
#define RX_EMPTY 4u
#define TX_FULL 2u
#define SPI_BUSY 16u
#define RX_IRQS 5u /* stock RX-threshold bit2 plus documented overflow bit0 */
#define RX_RING_SIZE 32u
_Static_assert((RX_RING_SIZE & (RX_RING_SIZE - 1)) == 0, "power of two ring");
enum { HW_OFF, HW_RESET, HW_READY, HW_TX_RESET, HW_TX, HW_DONE, HW_FAULT };
static volatile uint8_t phase;
#if K8_BLUETOOTH_STAGE >= 2
static volatile uint8_t wr, rd, next_tx, tx_length;
static volatile bool last_rx;
static uint8_t tx[BT_FRAME_MAX];
static uint16_t rx[RX_RING_SIZE];
static uint32_t reset_at;
#ifdef K8_BT_FUNCTIONAL
static uint8_t functional_clocked;
static volatile bool functional_recover;
static uint32_t functional_idle_at;
static bool functional_idle;
#endif
#endif
static volatile bt_spi_stats_t counters;
static uint32_t task_now;
#ifdef K8_PROFILE_STORAGE
bool bt_spi_storage_idle(void) {
    return phase==HW_READY && wr==rd && !functional_recover &&
           !(SPI_READ(STAT)&SPI_BUSY) && (SPI_READ(STAT)&RX_EMPTY);
}
void bt_spi_storage_defer_recovery(void) {
    phase=HW_FAULT; functional_recover=true;
}
#endif

#ifdef K8_BT_C1
static bt_c1_diag_t c1;
static bt_c1_trace_t c1_trace[BT_C1_TRACE_SLOTS];
static uint32_t c1_bt_since, c1_idle_since;
static bool c1_bt_seen, c1_idle_seen, c1_restore;
static uint8_t c1_last_pins;
static uint16_t c1_stamp(void) {
#    ifdef K8_BT_HOST_TEST
    extern uint16_t bt_c1_test_stamp(void);
    return bt_c1_test_stamp();
#    else
    return (uint16_t)st_lld_get_counter();
#    endif
}
/* Caller is either SPI IRQ or a foreground critical section. Fixed small stores,
 * no timer extension/division, allocation, printing or USB work in the IRQ. */
static void c1_log(uint8_t code, uint8_t value) {
#ifdef K8_BT_C3
    if (code==C1_PINS) return; /* levels remain in the meaningful write/clock records */
#endif
    if (c1.trace_count >= BT_C1_TRACE_SLOTS) {
        if (c1.trace_dropped != UINT16_MAX) ++c1.trace_dropped;
        return;
    }
    c1_trace[c1.trace_count++] = (bt_c1_trace_t){c1_stamp(), code, bt_spi_pins(),
                                              (uint16_t)SPI_READ(STAT), value, 0};
}
static void c1_stop(uint8_t reason, uint8_t status) {
    SN_GPIO0->BCLR = 1; c1_log(C1_REQUEST_LOW, 0);
    SPI_WRITE(CTRL0, (SPI_READ(CTRL0) & ~FIFO_RESET) | 4u); c1_log(C1_MISO_OFF, 1);
    SPI_WRITE(IE, 0); phase = HW_FAULT;
    c1.reason = reason; c1.status = status; c1_restore = true;
    c1_log(C1_STOP, reason);
}
void bt_spi_c1_diag(bt_c1_diag_t *out) { chSysLock(); *out = c1; chSysUnlock(); }
uint8_t bt_spi_c1_irq_mask(void) { return (uint8_t)(SPI_READ(IE)&0xFu); }
bool bt_spi_c1_trace(uint8_t index, bt_c1_trace_t *out) {
    chSysLock(); bool valid = index < c1.trace_count;
    if (valid) *out = c1_trace[index];
    chSysUnlock(); return valid;
}
bool bt_spi_c1_request(uint32_t now, bool usb_active, bool parser_empty, bool rgb_off) {
    chSysLock();
    c1.attempt_ms = now;
    uint8_t pins = bt_spi_pins(), reason = C1_OK;
    if (!(pins & 0x80)) reason = C1_MODE;
    else if (!usb_active) reason = C1_USB;
#ifndef K8_BT_C3B_RGB_TX_ENABLED
    else if (!rgb_off) reason = C1_DISABLED; /* C1/C3A qualification stays dark */
#endif
#ifdef K8_BT_C3
    else if (c1.request_id && (uint32_t)(now-c1.request_ms)<5000) reason=C1_RATE_LIMIT;
    else if (!bt_stack_probe_sweeps() || bt_stack_probe_unused(0)<256 || bt_stack_probe_unused(1)<512) reason=C1_STACK_MARGIN;
#endif
    else if (phase != HW_READY || c1_restore || !c1_bt_seen ||
             (uint32_t)(now-c1_bt_since)<250 || !c1_idle_seen ||
             (uint32_t)(now-c1_idle_since)<5) reason = C1_NOT_READY;
    else if (pins & 2) reason = C1_DIRECTION;
    else if (!(pins & 0x20) || (pins & 0x11) || (SPI_READ(STAT)&SPI_BUSY)) reason = C1_BUS_BUSY;
    else if (!parser_empty || wr != rd || !(SPI_READ(STAT)&RX_EMPTY)) reason = C1_RX_PENDING;
#ifdef K8_BT_C3B_RGB_TX_ENABLED
    (void)rgb_off;
#endif
    if (reason) {
        if (c1.rejected != UINT32_MAX) ++c1.rejected;
        c1.last_reject = reason;
        chSysUnlock(); return false; /* never queue a refused request */
    }
    ++c1.request_id; c1.request_ms = now; c1.terminal_ms = 0;
    c1.anchor_ticks = c1_stamp(); c1.trace_count = 0; c1.trace_dropped = 0;
    c1.queued = c1.clocked = c1.reason = c1.last_reject = 0; c1.status = C1_PREPARING;
    c1_last_pins = pins; c1_log(C1_REQUEST, 0x61);
    /* Stock Fn+B constructor 0x458A, exactly A6 51 61. No caller payload. */
    tx[0]=0xA6; tx[1]=0x51; tx[2]=0x61; tx_length=3; next_tx=0;
    phase = HW_TX_RESET; reset_at = now;
    SPI_WRITE(CTRL0, SPI_READ(CTRL0) | FIFO_RESET); c1_log(C1_FIFO_RESET, 0);
    chSysUnlock(); return true;
}
void bt_spi_c1_task(uint32_t now, bool usb_active) {
    chSysLock();
    uint8_t pins = bt_spi_pins();
    if (!(pins & 0x80)) { c1_bt_seen=false; c1_idle_seen=false; }
    else if (!c1_bt_seen) { c1_bt_seen=true; c1_bt_since=now; }
    bool idle = phase==HW_READY && usb_active && (pins&0x80) &&
                (pins&0x33)==0x20 && !(SPI_READ(STAT)&SPI_BUSY) &&
                (SPI_READ(STAT)&RX_EMPTY) && wr==rd;
    if (!idle) c1_idle_seen=false;
    else if (!c1_idle_seen) { c1_idle_seen=true; c1_idle_since=now; }
    if (phase==HW_TX || phase==HW_TX_RESET || phase==HW_DONE) {
        if ((pins^c1_last_pins)&0x23) { c1_log(C1_PINS,pins&0x23); c1_last_pins=pins; }
    }
    if (phase==HW_TX || phase==HW_TX_RESET) {
        if (!(pins&0x80)) c1_stop(C1_MODE,C1_ABORTED);
        else if (!usb_active) c1_stop(C1_USB,C1_ABORTED);
        else if ((uint32_t)(now-c1.request_ms)>=BT_TX_TIMEOUT_MS) c1_stop(C1_DEADLINE,C1_TIMEOUT);
        else if (pins&2) c1_stop(C1_COLLISION,C1_ERROR);
    }
    if (phase==HW_DONE) {
        c1.terminal_ms=now; phase=HW_READY; c1_log(C1_RX_READY,0);
    }
    bool recover = c1_restore && (pins&0x20) && !(SPI_READ(STAT)&SPI_BUSY);
    if (c1_restore && !c1.terminal_ms) c1.terminal_ms=now;
    if (recover) c1_restore=false;
    chSysUnlock();
    /* Never reset a FIFO/FSM while external CS/BUSY is active. A stuck master
     * leaves A0 low, SDODIS=1, IRQ masked and phase=fault without blocking scans. */
    if (recover) bt_spi_reinit(now);
}
#endif

#if K8_BLUETOOTH_STAGE >= 2
static void request_low(void) { SN_GPIO0->BCLR = 1; }
static void fault(void) {
#ifdef K8_BT_C1
    if (phase==HW_TX || phase==HW_TX_RESET || phase==HW_DONE) { c1_stop(C1_FIFO,C1_ERROR); return; }
#endif
    request_low();
#ifdef K8_BT_FUNCTIONAL
    SPI_WRITE(CTRL0, (SPI_READ(CTRL0)&~FIFO_RESET)|4u);
    /* Preserve the terminal fault until the transport consumes it. */
    functional_recover=phase!=HW_TX && phase!=HW_TX_RESET && phase!=HW_DONE;
#endif
    SPI_WRITE(IE, 0); phase = HW_FAULT;
}
static bool push_rx(uint16_t v) {
    if ((uint8_t)(wr - rd) >= RX_RING_SIZE) { ++counters.ring_overflow; fault(); return false; }
    rx[wr & (RX_RING_SIZE - 1)] = v; ++wr; return true;
}
#endif
#ifdef K8_BT_DIAGNOSTICS_V2
void bt_spi_clear_stats(void) { chSysLock(); memset((void *)&counters, 0, sizeof(counters)); chSysUnlock(); }
#endif
uint8_t bt_spi_pins(void) {
    /* bits0..5 A0/A1/MISO/MOSI/SCK/CS; D4/D5 mapped to bits6/7. Reads only. */
    return (SN_GPIO0->DATA & 0x3F) | ((SN_GPIO3->DATA & 0x30) << 2);
}
uint8_t bt_spi_phase(void) { return phase; }
void bt_spi_stats(bt_spi_stats_t *s) { chSysLock(); *s = counters; chSysUnlock(); }
void bt_spi_registers(uint32_t out[6]) {
    out[0] = SN_GPIO0->MODE; out[1] = SN_GPIO0->CFG;
    out[2] = out[3] = out[4] = out[5] = 0;
    if (SN_SYS1->AHBCLKEN & (1u << 12)) {
        out[2] = SPI_READ(CTRL0); out[3] = SPI_READ(CTRL1);
        out[4] = SPI_READ(STAT); out[5] = SPI_READ(RIS);
    }
}
void bt_spi_reinit(uint32_t now) {
#if K8_BLUETOOTH_STAGE >= 2
    chSysLock();
#ifdef K8_BT_C1
    /* Recheck after the foreground recovery decision, before disabling/resetting
     * the peripheral. These are idle samples, not an external-master bus lock. */
    if (phase==HW_FAULT && (!(SN_GPIO0->DATA&0x20) || (SPI_READ(STAT)&SPI_BUSY))) {
        c1_restore=true; chSysUnlock(); return;
    }
#endif
#ifdef K8_BT_FUNCTIONAL
    if (phase==HW_FAULT && (!(SN_GPIO0->DATA&0x20) || (SPI_READ(STAT)&SPI_BUSY))) {
        functional_recover=true; chSysUnlock(); return;
    }
#endif
    nvicDisableVector(SPI0_IRQn);
    SN_SYS1->AHBCLKEN |= (1u << 12);
    SPI_WRITE(IE, 0); SPI_WRITE(CTRL0, 0);
    /* Stage B+: known A0 inactive low, A1 pull-up. Keep A2..5 GPIO inputs
     * until SPIEN takes ownership: never drive master SCK/MOSI/SEL as GPIO.
     * Stock pre-SPI MODE low6=0x39; automatic peripheral override is documented. */
    SN_GPIO0->BCLR = 1; SN_GPIO0->BSET = 0x3E;
    SN_GPIO0->CFG &= ~0xFFFu;
    SN_GPIO0->MODE = (SN_GPIO0->MODE & ~0x3Fu) | 1u;
    uint32_t control = 0x708u; /* DL=7, MS=1, FORMAT=0, thresholds=0, AutoSEL=0 */
#    if K8_BLUETOOTH_STAGE == 2 || defined(K8_BT_FUNCTIONAL)
    control |= 4u; /* documented SDODIS: receive-only stage, no meaningful MISO data */
#    endif
    SPI_WRITE(CTRL1, 0); SPI_WRITE(CLKDIV, 2);
    /* DFDLY is not changed by stock; leave silicon reset/previous setting visible. */
    SPI_WRITE(CTRL0, control | FIFO_RESET); SPI_WRITE(IC, 0xF);
    wr = rd = next_tx = tx_length = 0; last_rx = false;
    phase = HW_RESET; reset_at = now; ++counters.resets;
    chSysUnlock();
#else
    (void)now; /* A is strictly passive: no GPIO/clock/NVIC writes. */
#endif
}
void bt_spi_init(uint32_t now) { task_now = now; bt_spi_reinit(now); }
void bt_spi_off(void) {
#if K8_BLUETOOTH_STAGE >= 2
    chSysLock(); nvicDisableVector(SPI0_IRQn); SPI_WRITE(IE, 0); request_low();
    SPI_WRITE(CTRL0, SPI_READ(CTRL0) & ~SPI_EN); phase = HW_OFF;
    chSysUnlock();
#endif
}
void bt_spi_task(uint32_t now) {
    task_now = now;
#ifdef K8_BT_FUNCTIONAL
    /* Retain the proven SDODIS=1 failure state until CS/BUSY is idle.
     * The vendor describes MISO=0; this is not a claim of high impedance. */
    if (functional_recover && (bt_spi_pins()&0x20) && !(SPI_READ(STAT)&SPI_BUSY)) {
        functional_recover=false;bt_spi_reinit(now);
    }
    bool idle=phase==HW_READY && (bt_spi_pins()&0xB3)==0xA0 &&
              !(SPI_READ(STAT)&SPI_BUSY) && (SPI_READ(STAT)&RX_EMPTY) && wr==rd;
    if (!idle) functional_idle=false;
    else if (!functional_idle) {functional_idle=true;functional_idle_at=now;}
    if ((phase==HW_TX || phase==HW_TX_RESET) && !(bt_spi_pins()&0x80)) fault();
#endif
#if K8_BLUETOOTH_STAGE >= 2
    if (phase != HW_RESET && phase != HW_TX_RESET) return;
    if ((SPI_READ(CTRL0) & FIFO_RESET) || (SPI_READ(STAT) & SPI_BUSY)) {
        if ((uint32_t)(now - reset_at) >= 5) {
            ++counters.reset_timeouts;
#ifdef K8_BT_C1
            if (phase==HW_TX_RESET) { chSysLock(); c1_stop(C1_RESET_DEADLINE,C1_ERROR); chSysUnlock(); }
            else
#endif
            fault(); /* 5ms alpha reset deadline, not measured */
        }
        return;
    }
    chSysLock();
    if (phase == HW_RESET) {
        SPI_WRITE(IC, 0xF); SPI_WRITE(CTRL0, SPI_READ(CTRL0) | SPI_EN);
        SPI_WRITE(IE, RX_IRQS); NVIC_ClearPendingIRQ(SPI0_IRQn);
        nvicEnableVector(SPI0_IRQn, 0); phase = HW_READY;
#ifdef K8_BT_C1
        if (c1.request_id) c1_log(C1_RX_READY,0);
#endif
    } else if (!(SN_GPIO0->DATA & 2) && (SN_GPIO0->DATA & 0x20)) {
#ifdef K8_BT_C1
        /* Three bytes fit the documented 8-word FIFO. Preload all before request,
         * avoiding an inter-byte refill deadline under RGB/USB interrupts. Stock
         * 0x407E A5 path also requests after preload; Fn+B raises request earlier. */
        for (uint8_t i=0;i<3;++i) {
            if (SPI_READ(STAT)&TX_FULL) { c1_stop(C1_FIFO,C1_ERROR); chSysUnlock(); return; }
            SPI_WRITE(DATA,tx[i]); ++c1.queued;
        }
        c1_log(C1_PRELOAD,3);
        if ((bt_spi_pins()&0xB3)!=0xA0 || (SPI_READ(STAT)&SPI_BUSY) || !(SPI_READ(STAT)&RX_EMPTY)) {
            c1_stop(C1_COLLISION,C1_ERROR); chSysUnlock(); return;
        }
        SPI_WRITE(CTRL0,SPI_READ(CTRL0)&~4u); c1_log(C1_MISO_ON,0);
        phase=HW_TX; c1.status=C1_TRANSMITTING;
        SN_GPIO0->BSET=1; c1_log(C1_REQUEST_HIGH,1);
#elif defined(K8_BT_FUNCTIONAL)
        /* Same preload -> MISO enable -> A0 request order as verified C1.
         * Fill at most the documented FIFO depth; IRQ refills with lookahead. */
        next_tx=0;functional_clocked=0;
        while (next_tx<tx_length && next_tx<8) {
            if (SPI_READ(STAT)&TX_FULL) {fault();chSysUnlock();return;}
            SPI_WRITE(DATA,tx[next_tx++]);
        }
        if ((bt_spi_pins()&0xB3)!=0xA0 || (SPI_READ(STAT)&SPI_BUSY) || !(SPI_READ(STAT)&RX_EMPTY)) {
            fault();chSysUnlock();return;
        }
        SPI_WRITE(CTRL0,SPI_READ(CTRL0)&~4u);
        phase=HW_TX;SN_GPIO0->BSET=1;
#else
        SPI_WRITE(DATA, tx[0]); next_tx = 1; phase = HW_TX;
        SN_GPIO0->BSET = 1; /* request AFTER preload, as in stock A5 path 0x407E */
#endif
    }
    chSysUnlock();
#endif
}
static bool start(const bt_frame_t *f) {
#if K8_BLUETOOTH_STAGE >= 3
    if (!bt_tx_valid(f)) return false;
#ifdef K8_BT_FUNCTIONAL
    /* Explicit protocol allowlist only; unknown 51/60 handshake stays disabled. */
    if (f->data[0]==0xA6 && f->data[2]==0x60) return false;
    if (!bt_stack_probe_sweeps() || bt_stack_probe_unused(0)<256 || bt_stack_probe_unused(1)<512) return false;
#endif
    chSysLock();
    bool ready = phase == HW_READY && !(SN_GPIO0->DATA & 2) && (SN_GPIO0->DATA & 0x20) &&
                 !(SPI_READ(STAT) & SPI_BUSY) && (SPI_READ(STAT) & RX_EMPTY);
#ifdef K8_BT_FUNCTIONAL
    ready=ready && (bt_spi_pins()&0xB3)==0xA0 && wr==rd && functional_idle &&
          (uint32_t)(task_now-functional_idle_at)>=5;
#endif
    if (ready) {
        memcpy(tx, f->data, f->length); tx_length = f->length; next_tx = 0;
        phase = HW_TX_RESET; reset_at = task_now;
        SPI_WRITE(CTRL0, SPI_READ(CTRL0) | FIFO_RESET);
    }
    chSysUnlock(); return ready;
#else
    (void)f; return false;
#endif
}
static bt_hw_result_t poll(void) {
    if (phase == HW_DONE) { phase = HW_READY; return BT_HW_DONE; }
    if (phase == HW_FAULT || phase == HW_OFF) return BT_HW_FAULT;
    return BT_HW_BUSY;
}
static void abort_tx(void) {
#if K8_BLUETOOTH_STAGE >= 2
#ifdef K8_BT_FUNCTIONAL
    chSysLock();fault();functional_recover=true;chSysUnlock();
#else
    bt_spi_reinit(task_now);
#endif
#endif
}
const bt_hw_ops_t bt_spi_ops = {start, poll, abort_tx};
bool bt_spi_take(uint16_t *v) {
#if K8_BLUETOOTH_STAGE >= 2
    chSysLock();
    bool available = rd != wr;
    if (available) { *v = rx[rd & (RX_RING_SIZE - 1)]; ++rd; }
    chSysUnlock(); return available;
#else
    (void)v; return false;
#endif
}

#if K8_BLUETOOTH_STAGE >= 2
void Vector58(void) {
    ++counters.irq;
#ifdef K8_BT_RGB_TX_LOAD
    bt_load_spi_irq();
#endif
#ifdef K8_BT_C1
    if (phase==HW_TX) {
        uint8_t pins=bt_spi_pins();
        if ((pins^c1_last_pins)&0x23) { c1_log(C1_PINS,pins&0x23); c1_last_pins=pins; }
    }
#endif
    uint32_t ris = SPI_READ(RIS);
    if (ris & 1) { ++counters.fifo_errors; SPI_WRITE(IC, 0xF); fault(); return; }
    /* At most one FIFO depth per IRQ: bounded even with continuous external SCK. */
    for (uint8_t i = 0; i < 8 && !(SPI_READ(STAT) & RX_EMPTY); ++i) {
        bool receiving = (SN_GPIO0->DATA & 2) != 0;
        uint8_t b = (uint8_t)SPI_READ(DATA); ++counters.rx_bytes;
        if (receiving) {
#ifdef K8_BT_RGB_TX_LOAD
            bt_load_first_rx();
#endif
            if (phase == HW_TX) {
                ++counters.direction_errors;
#ifdef K8_BT_C1
                c1_stop(C1_COLLISION,C1_ERROR);
#else
                fault();
#endif
                break;
            }
            if (!push_rx((uint16_t)b | (last_rx ? 0 : 0x100))) break;
        } else {
            if (last_rx && !push_rx(0x200)) break;
            if (phase == HW_TX) {
                ++counters.tx_bytes;
#ifdef K8_BT_C1
                ++c1.clocked; c1_log(C1_CLOCK,c1.clocked);
                if (c1.clocked==3) {
                    request_low(); c1_log(C1_REQUEST_LOW,0);
                    SPI_WRITE(CTRL0,SPI_READ(CTRL0)|4u); c1_log(C1_MISO_OFF,1);
                    phase=HW_DONE; ++counters.tx_complete; c1.status=C1_COMPLETE;
                    c1_log(C1_DONE,3);
#ifdef K8_BT_RGB_TX_LOAD
                    bt_load_tx_done();
#endif
                }
#elif defined(K8_BT_FUNCTIONAL)
                ++functional_clocked;
                if (functional_clocked==tx_length) {
                    request_low();SPI_WRITE(CTRL0,SPI_READ(CTRL0)|4u);
                    phase=HW_DONE;++counters.tx_complete;
                } else if (next_tx<tx_length) {
                    if (SPI_READ(STAT)&TX_FULL) {++counters.fifo_errors;fault();break;}
                    SPI_WRITE(DATA,tx[next_tx++]);
                }
#else
                if (next_tx < tx_length) {
                    /* More received bytes before the next byte is loaded imply possible
                     * slave TX underflow; do not report a corrupt frame as completed. */
                    if (!(SPI_READ(STAT) & RX_EMPTY) || (SPI_READ(STAT) & TX_FULL)) {
                        ++counters.fifo_errors; fault(); break;
                    }
                    SPI_WRITE(DATA, tx[next_tx++]);
                } else { request_low(); phase = HW_DONE; ++counters.tx_complete; }
#endif
            } else {
                ++counters.direction_errors;
#ifdef K8_BT_C1
                if (phase==HW_DONE) c1_stop(C1_EXTRA_CLOCK,C1_ERROR); else fault();
#else
                fault();
#endif
                break;
            }
        }
        last_rx = receiving;
    }
    SPI_WRITE(IC, 0xF);
    if (!(SPI_READ(STAT) & RX_EMPTY)) { ++counters.fifo_errors; fault(); }
}
#endif
