#include "bt_metrics.h"
#include <string.h>
static bt_metrics_t metrics;
static uint32_t previous, initialized_at;
static uint8_t last_pins;
static bool sampled, pins_sampled;
static void increment(uint32_t *v) { if (*v != UINT32_MAX) ++*v; }
void bt_metrics_init(uint32_t now) {
    memset(&metrics, 0, sizeof(metrics));
    previous = initialized_at = now; sampled = pins_sampled = false;
}
uint32_t bt_metrics_scan(uint32_t now, uint8_t pins) {
    if (!sampled) { metrics.first_gap = now - initialized_at; sampled = true; }
    else {
        uint32_t gap = now - previous; /* unsigned wrap-safe for <2^32 ms */
        if (gap > metrics.boot_max) metrics.boot_max = gap;
        if (gap > metrics.window_max) metrics.window_max = gap;
        if (metrics.samples != UINT32_MAX) { ++metrics.samples; metrics.sum_ms += gap; }
        const uint8_t thresholds[4] = {2, 5, 10, 50};
        for (uint8_t i = 0; i < 4; ++i) if (gap > thresholds[i]) increment(&metrics.over[i]);
    }
    previous = now;
    if (pins_sampled) {
        const uint8_t bits[5] = {0, 1, 5, 6, 7};
        for (uint8_t i = 0; i < 5; ++i) if ((pins ^ last_pins) & (1u << bits[i])) increment(&metrics.gpio_edges[i]);
    }
    last_pins = pins; pins_sampled = true; increment(&metrics.gpio_samples);
    return metrics.boot_max;
}
void bt_metrics_reset(void) {
    uint32_t boot = metrics.boot_max, first = metrics.first_gap, generation = metrics.generation + 1;
    memset(&metrics, 0, sizeof(metrics));
    metrics.boot_max = boot; metrics.first_gap = first; metrics.generation = generation;
    /* Keep previous timestamp/pins: reset does not hide the interval or edge spanning it. */
}
const bt_metrics_t *bt_metrics_get(void) { return &metrics; }
void bt_metrics_rgb_mask_observed(bool unmasked) { if (unmasked) increment(&metrics.rgb_unmasked); }
void bt_metrics_rgb_record(uint16_t start, uint16_t end) {
    uint16_t elapsed = (uint16_t)(end - start);
    if (elapsed > metrics.rgb_max) metrics.rgb_max = elapsed;
    if (metrics.rgb_samples != UINT32_MAX) { ++metrics.rgb_samples; metrics.rgb_sum += elapsed; }
}
