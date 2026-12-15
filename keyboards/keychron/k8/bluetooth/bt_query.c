/* Temporal response association only: Cypress packets contain no request ID. */
#include "bt_query.h"
#include "bt_c1.h"
#include "bt_rx_capture.h"
#ifdef K8_BT_RGB_TX_LOAD
#include "bt_rgb_load.h"
#include "bt_rgb_boot.h"
#endif
#include <string.h>
static bt_query_diag_t query;
const bt_query_diag_t *bt_query_get(void) { return &query; }
void bt_query_start(void) { memset(&query,0,sizeof(query));query.baseline_id=bt_capture_last_id();query.state=QUERY_TX; }
static bool pending(void) { return query.state==QUERY_TX || query.state==QUERY_RESPONSE; }
void bt_query_task(uint32_t now,bool usb,bool bluetooth) {
    if (!pending()) return;
    bt_c1_diag_t d;bt_spi_c1_diag(&d);
    if (!usb || !bluetooth) query.state=QUERY_ABORTED;
    else if (d.status==C1_TIMEOUT || d.status==C1_ABORTED || d.status==C1_ERROR) query.state=QUERY_TX_FAILED;
    else if ((uint32_t)(now-d.request_ms)>=1000) query.state=QUERY_TIMEOUT;
    else if (d.status==C1_COMPLETE) query.state=QUERY_RESPONSE;
}
void bt_query_rx(const uint8_t *data,uint8_t n,uint8_t result,uint32_t frame_id,uint32_t now) {
    if (!pending()) return;
    bt_c1_diag_t d;bt_spi_c1_diag(&d);
    /* A fast response can be parsed before foreground RX_ready: IRQ completion,
     * rather than terminal_ms, is the gate. Startup/B1/unknown/pre-TX do not match. */
    bool expected=data && n==3 && data[0]==0xB6 && data[1]==0x5A &&
                  ((data[2]==1 && result==2) || (data[2]==2 && result==3) || (data[2]==4 && result==4));
    if ((uint32_t)(now-d.request_ms)>=1000) { query.state=QUERY_TIMEOUT;return; }
    uint32_t advance=frame_id-query.baseline_id;
    if (expected && advance && advance<0x80000000u && d.status==C1_COMPLETE && d.clocked==3) {
        query.frame_id=frame_id;query.time_ms=now;query.code=data[2];query.state=QUERY_CANDIDATE;
#ifdef K8_BT_RGB_TX_LOAD
        bt_load_candidate(bt_rgb_boot_mode(),bt_rgb_boot_enabled());
#endif
    } else if (query.ignored!=UINT16_MAX) ++query.ignored;
}
