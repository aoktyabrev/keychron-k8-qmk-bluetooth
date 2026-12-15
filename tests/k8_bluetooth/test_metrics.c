#include "bt_metrics.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    bt_metrics_init(0);
    assert(!bt_metrics_scan(160,0)); /* first startup interval excluded */
    assert(bt_metrics_get()->first_gap==160 && !bt_metrics_get()->samples);
    const uint32_t intervals[]={2,3,5,6,10,11,50,51};
    uint32_t now=160;
    for(unsigned i=0;i<8;++i) {now+=intervals[i];bt_metrics_scan(now,i&1);}
    const bt_metrics_t *m=bt_metrics_get();
    assert(m->boot_max==51 && m->window_max==51 && m->samples==8 && m->sum_ms==138);
    assert(m->over[0]==7 && m->over[1]==5 && m->over[2]==3 && m->over[3]==1);
    assert(m->gpio_edges[0]==7 && !m->gpio_edges[1]);
    bt_metrics_rgb_record(65530,4);bt_metrics_rgb_mask_observed(true);
    assert(m->rgb_max==10 && m->rgb_sum==10 && m->rgb_unmasked==1);
    bt_metrics_reset();assert(m->boot_max==51 && !m->window_max && !m->samples && m->generation==1);
    assert(m->first_gap==160 && !m->rgb_samples && !m->gpio_edges[0]);
    bt_metrics_scan(now+1,1);assert(m->window_max==1 && m->samples==1);
    bt_metrics_init(UINT32_MAX-2);bt_metrics_scan(UINT32_MAX-1,0);bt_metrics_scan(3,0);
    assert(m->boot_max==5 && m->sum_ms==5);
    puts("Metrics: startup separated, timer wrap, strict thresholds, window reset, GPIO edges and modulo RGB span passed");
}
