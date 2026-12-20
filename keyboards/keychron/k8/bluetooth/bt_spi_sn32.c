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
#include "bt_stack_probe.h"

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
static volatile uint8_t wr, rd, next_tx, tx_length;
static volatile bool last_rx;
static uint8_t tx[BT_FRAME_MAX];
static uint16_t rx[RX_RING_SIZE];
static uint32_t reset_at;
static uint8_t functional_clocked;
static volatile bool functional_recover;
static uint32_t functional_idle_at;
static bool functional_idle;
static volatile bt_spi_stats_t counters;
static uint32_t task_now;
bool bt_spi_storage_idle(void) {
    return phase==HW_READY && wr==rd && !functional_recover &&
           !(SPI_READ(STAT)&SPI_BUSY) && (SPI_READ(STAT)&RX_EMPTY);
}
/* Caller holds the critical section (profile_session.c). */
void bt_spi_storage_defer_recovery(void) {
    phase=HW_FAULT; functional_recover=true;
}


static void request_low(void) { SN_GPIO0->BCLR = 1; }
static void fault(void) {
    request_low();
    SPI_WRITE(CTRL0, (SPI_READ(CTRL0)&~FIFO_RESET)|4u);
    /* Preserve the terminal fault until the transport consumes it. */
    functional_recover=phase!=HW_TX && phase!=HW_TX_RESET && phase!=HW_DONE;
    SPI_WRITE(IE, 0); phase = HW_FAULT;
}
static bool push_rx(uint16_t v) {
    if ((uint8_t)(wr - rd) >= RX_RING_SIZE) { ++counters.ring_overflow; fault(); return false; }
    rx[wr & (RX_RING_SIZE - 1)] = v; ++wr; return true;
}
void bt_spi_clear_stats(void) { chSysLock(); memset((void *)&counters, 0, sizeof(counters)); chSysUnlock(); }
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
    chSysLock();
    if (phase==HW_FAULT && (!(SN_GPIO0->DATA&0x20) || (SPI_READ(STAT)&SPI_BUSY))) {
        functional_recover=true; chSysUnlock(); return;
    }
    nvicDisableVector(SPI0_IRQn);
    SN_SYS1->AHBCLKEN |= (1u << 12);
    SPI_WRITE(IE, 0); SPI_WRITE(CTRL0, 0);
    /* A0 inactive low, A1 pull-up. Keep A2..5 GPIO inputs
     * until SPIEN takes ownership: never drive master SCK/MOSI/SEL as GPIO.
     * Stock pre-SPI MODE low6=0x39; automatic peripheral override is documented. */
    SN_GPIO0->BCLR = 1; SN_GPIO0->BSET = 0x3E;
    SN_GPIO0->CFG &= ~0xFFFu;
    SN_GPIO0->MODE = (SN_GPIO0->MODE & ~0x3Fu) | 1u;
    uint32_t control = 0x708u; /* DL=7, MS=1, FORMAT=0, thresholds=0, AutoSEL=0 */
    control |= 4u; /* documented SDODIS: MISO disabled until a frame is preloaded */
    SPI_WRITE(CTRL1, 0); SPI_WRITE(CLKDIV, 2);
    /* DFDLY is not changed by stock; leave silicon reset/previous setting visible. */
    SPI_WRITE(CTRL0, control | FIFO_RESET); SPI_WRITE(IC, 0xF);
    wr = rd = next_tx = tx_length = 0; last_rx = false;
    phase = HW_RESET; reset_at = now; ++counters.resets;
    chSysUnlock();
}
void bt_spi_init(uint32_t now) { task_now = now; bt_spi_reinit(now); }
void bt_spi_off(void) {
    chSysLock(); nvicDisableVector(SPI0_IRQn); SPI_WRITE(IE, 0); request_low();
    SPI_WRITE(CTRL0, SPI_READ(CTRL0) & ~SPI_EN); phase = HW_OFF;
    chSysUnlock();
}
void bt_spi_task(uint32_t now) {
    task_now = now;
    /* Retain the proven SDODIS=1 failure state until CS/BUSY is idle.
     * The vendor describes MISO=0; this is not a claim of high impedance. */
    if (functional_recover && (bt_spi_pins()&0x20) && !(SPI_READ(STAT)&SPI_BUSY)) {
        functional_recover=false;bt_spi_reinit(now);
    }
    bool idle=phase==HW_READY && (bt_spi_pins()&0xB3)==0xA0 &&
              !(SPI_READ(STAT)&SPI_BUSY) && (SPI_READ(STAT)&RX_EMPTY) && wr==rd;
    if (!idle) functional_idle=false;
    else if (!functional_idle) {functional_idle=true;functional_idle_at=now;}
    /* fault() read-modify-writes CTRL0/IE that the priority-0 ISR also
     * writes, so foreground callers must hold the PRIMASK critical section. */
    if ((phase==HW_TX || phase==HW_TX_RESET) && !(bt_spi_pins()&0x80)) {
        chSysLock(); fault(); chSysUnlock();
    }
    if (phase != HW_RESET && phase != HW_TX_RESET) return;
    if ((SPI_READ(CTRL0) & FIFO_RESET) || (SPI_READ(STAT) & SPI_BUSY)) {
        if ((uint32_t)(now - reset_at) >= 5) {
            chSysLock();
            ++counters.reset_timeouts;
            fault(); /* 5 ms reset deadline (design limit, not a measured value) */
            chSysUnlock();
        }
        return;
    }
    chSysLock();
    if (phase == HW_RESET) {
        SPI_WRITE(IC, 0xF); SPI_WRITE(CTRL0, SPI_READ(CTRL0) | SPI_EN);
        SPI_WRITE(IE, RX_IRQS); NVIC_ClearPendingIRQ(SPI0_IRQn);
        nvicEnableVector(SPI0_IRQn, 0); phase = HW_READY;
    } else if (!(SN_GPIO0->DATA & 2) && (SN_GPIO0->DATA & 0x20)) {
        /* Preload -> MISO enable -> A0 request order, as verified on hardware.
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
    }
    chSysUnlock();
}
static bool start(const bt_frame_t *f) {
    if (!bt_tx_valid(f)) return false;
    /* Explicit protocol allowlist only; unknown 51/60 handshake stays disabled. */
    if (f->data[0]==0xA6 && f->data[2]==0x60) return false;
    if (!bt_stack_probe_sweeps() || bt_stack_probe_unused(0)<256 || bt_stack_probe_unused(1)<512) return false;
    chSysLock();
    bool ready = phase == HW_READY && !(SN_GPIO0->DATA & 2) && (SN_GPIO0->DATA & 0x20) &&
                 !(SPI_READ(STAT) & SPI_BUSY) && (SPI_READ(STAT) & RX_EMPTY);
    ready=ready && (bt_spi_pins()&0xB3)==0xA0 && wr==rd && functional_idle &&
          (uint32_t)(task_now-functional_idle_at)>=5;
    if (ready) {
        memcpy(tx, f->data, f->length); tx_length = f->length; next_tx = 0;
        phase = HW_TX_RESET; reset_at = task_now;
        SPI_WRITE(CTRL0, SPI_READ(CTRL0) | FIFO_RESET);
    }
    chSysUnlock(); return ready;
}
static bt_hw_result_t poll(void) {
    if (phase == HW_DONE) { phase = HW_READY; return BT_HW_DONE; }
    if (phase == HW_FAULT || phase == HW_OFF) return BT_HW_FAULT;
    return BT_HW_BUSY;
}
static void abort_tx(void) {
    chSysLock();fault();functional_recover=true;chSysUnlock();
}
const bt_hw_ops_t bt_spi_ops = {start, poll, abort_tx};
bool bt_spi_take(uint16_t *v) {
    chSysLock();
    bool available = rd != wr;
    if (available) { *v = rx[rd & (RX_RING_SIZE - 1)]; ++rd; }
    chSysUnlock(); return available;
}

void Vector58(void) {
    ++counters.irq;
    uint32_t ris = SPI_READ(RIS);
    if (ris & 1) { ++counters.fifo_errors; SPI_WRITE(IC, 0xF); fault(); return; }
    /* At most one FIFO depth per IRQ: bounded even with continuous external SCK. */
    for (uint8_t i = 0; i < 8 && !(SPI_READ(STAT) & RX_EMPTY); ++i) {
        bool receiving = (SN_GPIO0->DATA & 2) != 0;
        uint8_t b = (uint8_t)SPI_READ(DATA); ++counters.rx_bytes;
        if (receiving) {
            if (phase == HW_TX) {
                ++counters.direction_errors;
                fault();
                break;
            }
            if (!push_rx((uint16_t)b | (last_rx ? 0 : 0x100))) break;
        } else {
            if (last_rx && !push_rx(0x200)) break;
            if (phase == HW_TX) {
                ++counters.tx_bytes;
                ++functional_clocked;
                if (functional_clocked==tx_length) {
                    request_low();SPI_WRITE(CTRL0,SPI_READ(CTRL0)|4u);
                    phase=HW_DONE;++counters.tx_complete;
                } else if (next_tx<tx_length) {
                    if (SPI_READ(STAT)&TX_FULL) {++counters.fifo_errors;fault();break;}
                    SPI_WRITE(DATA,tx[next_tx++]);
                }
            } else {
                ++counters.direction_errors;
                fault();
                break;
            }
        }
        last_rx = receiving;
    }
    SPI_WRITE(IC, 0xF);
    if (!(SPI_READ(STAT) & RX_EMPTY)) { ++counters.fifo_errors; fault(); }
}
