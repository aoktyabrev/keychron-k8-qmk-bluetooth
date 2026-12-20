#include "bt_debug.h"
#include "runtime_feedback.h"
#ifdef K8_BLUETOOTH_DEBUG
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "timer.h"
#include "usb_descriptor.h"
#include <string.h>
#include "bt_metrics.h"
#include "ch.h"
#include "bt_rx_capture.h"
#include "bt_rgb_boot.h"

/* Foreground-only ring: 8 records x 4 bytes. Never print from an ISR. */
typedef struct { uint16_t time; uint8_t code, value; } debug_event_t;
static debug_event_t events[8];
static uint8_t event_head, event_count, sequence, kind;
static uint16_t dropped;
static uint32_t last_packet;
static bt_frame_t last_tx, last_rx;
static uint8_t snapshots[2][32];
static volatile uint8_t published;
static uint8_t *packet;
extern bt_transport_t k8_bt_link;
extern bt_state_t k8_bt_state;
extern uint32_t k8_bt_unsupported, k8_bt_max_scan_gap;
void bt_debug_clear_stats(void) { event_head = event_count = 0; dropped = 0; }
void bt_debug_rx_capture(const uint8_t *data, uint8_t length, uint8_t result, uint32_t now) {
    bt_capture_store(data,length,result,now,bt_spi_pins(),bt_rgb_boot_mode(),bt_rgb_boot_enabled());
}
void bt_debug_event(uint8_t code, uint8_t value) {
    if (event_count == 8) { event_head = (event_head + 1) & 7; --event_count; ++dropped; }
    events[(event_head + event_count) & 7] = (debug_event_t){timer_read(), code, value}; ++event_count;
}
void bt_debug_frame(bool tx, const bt_frame_t *f) {
    if (tx) last_tx = *f; else last_rx = *f;
    bt_debug_event(tx ? 1 : 4, f->data[0]);
}
static void word(uint8_t index, uint32_t value) {
    for (uint8_t i = 0; i < 4; ++i) packet[7 + index * 4 + i] = (uint8_t)(value >> (8 * i));
}
void k8_bt_debug_task(uint32_t now) {
    if ((uint32_t)(now - last_packet) < 100) return;
    last_packet = now;
    packet = snapshots[published ^ 1u];
    memset(packet, 0, 32); memcpy(packet, "K8B", 3);
    packet[3] = 7;
    packet[4] = kind; packet[5] = sequence++; packet[6] = 5;
    bt_spi_stats_t hw; bt_spi_stats(&hw);
    const bt_link_stats_t *s = &k8_bt_link.stats;
    switch (kind) {
        case 40: k8_feedback_diag(packet+7); break;
        case 0:
            packet[7] = k8_bt_state.route; packet[8] = k8_bt_state.desired;
            packet[9] = k8_bt_state.radio; packet[10] = bt_spi_pins(); packet[11] = bt_spi_phase();
            packet[12] = k8_bt_state.slot; packet[13] = k8_bt_state.leds;
            packet[14] = k8_bt_state.battery_status; packet[15] = k8_bt_state.last_event;
            packet[16] = k8_bt_link.count; packet[17] = k8_bt_state.switching;
            packet[18] = k8_bt_link.active; packet[19] = TOTAL_INTERFACES;
            packet[20] = KEYBOARD_IN_EPNUM; packet[21] = SHARED_IN_EPNUM;
            packet[22] = RAW_IN_EPNUM; packet[23] = RAW_OUT_EPNUM;
            packet[24] = RAW_INTERFACE;
            break;
        case 1:
            word(0, hw.irq); word(1, hw.rx_bytes); word(2, hw.tx_bytes);
            word(3, hw.tx_complete); word(4, hw.fifo_errors); word(5, hw.ring_overflow); break;
        case 2:
            word(0, s->completed); word(1, s->received); word(2, s->timeouts);
            word(3, s->queue_full); word(4, s->malformed); word(5, s->rx_timeouts); break;
        case 3: case 4: {
            const bt_frame_t *f = kind == 3 ? &last_tx : &last_rx;
            packet[7] = f->length; memcpy(packet + 8, f->data, BT_FRAME_MAX); break;
        }
        case 5: {
            uint32_t regs[6]; bt_spi_registers(regs);
            for (uint8_t i = 0; i < 6; ++i) word(i, regs[i]);
            break;
        }
        case 6:
            packet[7] = event_count > 5 ? 5 : event_count;
            packet[28] = dropped; packet[29] = dropped >> 8;
            for (uint8_t i = 0; i < packet[7]; ++i) {
                debug_event_t e = events[event_head]; event_head = (event_head + 1) & 7; --event_count;
                packet[8+i*4] = e.time; packet[9+i*4] = e.time >> 8;
                packet[10+i*4] = e.code; packet[11+i*4] = e.value;
            }
            break;
        case 7:
            word(0, hw.direction_errors); word(1, hw.resets); word(2, hw.reset_timeouts);
            word(3, s->failures); word(4, k8_bt_max_scan_gap); word(5, k8_bt_unsupported); break;
        case 8: {
            const bt_metrics_t *m = bt_metrics_get();
            word(0,m->boot_max); word(1,m->window_max); word(2,m->first_gap); word(3,m->samples);
            word(4,(uint32_t)m->sum_ms); word(5,(uint32_t)(m->sum_ms >> 32)); break;
        }
        case 9: {
            const bt_metrics_t *m = bt_metrics_get();
            for (uint8_t i=0;i<4;++i) word(i,m->over[i]);
            word(4,m->generation); word(5,now); break;
        }
        case 10: {
            const bt_metrics_t *m = bt_metrics_get();
            for (uint8_t i=0;i<5;++i) word(i,m->gpio_edges[i]);
            word(5,m->gpio_samples); break;
        }
        case 11: {
            const bt_metrics_t *m = bt_metrics_get();
            chSysLock();
            uint32_t count=m->rgb_samples, max=m->rgb_max, unmasked=m->rgb_unmasked;
            uint64_t total=m->rgb_sum;
            chSysUnlock();
            word(0,count); word(1,max); word(2,(uint32_t)total); word(3,(uint32_t)(total >> 32));
            word(4,OSAL_ST_FREQUENCY);
            word(5,1 | (unmasked ? 4 : 0)); /* full callback, not continuous PRIMASK interval */
            break;
        }
        case 12: {
            uint32_t total,lost; uint8_t early,recent;
            bt_capture_meta(&total,&lost,&early,&recent);
            word(0,total);word(1,lost);word(2,now);
            packet[19]=early;packet[20]=recent;packet[21]=BT_CAPTURE_SLOTS;
            packet[22]=BT_CAPTURE_EARLY;packet[23]=1; /* capture wire format */
            packet[24]=2;packet[25]=bt_rgb_boot_mode();packet[26]=bt_rgb_boot_enabled();
            break;
        }
        default: {
            if (kind>=13 && kind<13+BT_CAPTURE_SLOTS) {
                bt_capture_record_t r;
                uint8_t slot=kind-13;
                packet[21]=slot;
                if (bt_capture_get(slot,&r)) {
                    word(0,r.time_ms);word(1,r.id);
                    packet[15]=r.length;packet[16]=r.result;
                    memcpy(packet+17,r.data,3);packet[20]=r.pins;
                    packet[22]=r.rgb_mode;packet[23]=r.rgb_enabled;
                }
            }
            break;
        }
    }
    for (uint8_t i = 0; i < 31; ++i) packet[31] ^= packet[i];
    kind = kind == 40 ? 0 : kind == 24 ? 40 : kind+1;
    /* Publishing index is a single-byte store; the USB ISR copies the old or
     * new completed page, never the page currently being filled. */
    __asm__ volatile("" ::: "memory");
    published ^= 1u;
}
void k8_bt_debug_get_report(uint8_t data[32]) { memcpy(data, snapshots[published], 32); }
#else
void bt_debug_event(uint8_t code, uint8_t value) { (void)code; (void)value; }
void bt_debug_frame(bool tx, const bt_frame_t *f) { (void)tx; (void)f; }
void bt_debug_clear_stats(void) {}
void bt_debug_rx_capture(const uint8_t *data, uint8_t length, uint8_t result, uint32_t now) {
    (void)data; (void)length; (void)result; (void)now;
}
#endif
