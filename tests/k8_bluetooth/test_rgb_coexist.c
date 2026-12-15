/* Compile the actual RGB driver against explicit PWM/GPIO ownership fixtures. */
#include "rgb_matrix.h"
#include "bt_metrics.h"
#include "bt_spi_sn32.h"
#include "bt_hal.h"
#ifdef K8_BT_RGB_TX_LOAD
#include "bt_rgb_load.h"
#endif
#ifdef K8_BT_C1
#include "bt_c1.h"
static bool transmitting;
uint16_t bt_c1_test_stamp(void){static uint16_t t;return ++t;}
#endif
#ifdef K8_BT_C3
uint32_t bt_stack_probe_sweeps(void){return 1;}
uint16_t bt_stack_probe_unused(uint8_t bank){return bank?1024:512;}
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
PWMDriver PWMD1;
led_config_t g_led_config;
matrix_row_t raw_matrix[6];
extern RGB led_state[87];
void SN32F24xB_init(void);
void rgb_callback(PWMDriver *);
static bool in_isr;
mock_gpio_t mock_gpio0,mock_gpio3;mock_sys_t mock_sys;
static uint32_t regs[9];static bool rx_pending;static uint8_t rx_byte;
void Vector58(void);
void chSysLock(void){assert(!in_isr);}
void chSysUnlock(void){assert(!in_isr);}
void nvicDisableVector(unsigned n){assert(n==6);}
void nvicEnableVector(unsigned n,unsigned p){assert(n==6&&p==0);}
void NVIC_ClearPendingIRQ(unsigned n){assert(n==6);}
uint32_t mock_spi_read(unsigned r){
 if(r==R_CTRL0)regs[r]&=~0xC0u;
 if(r==R_STAT)return rx_pending?0:4;
 if(r==R_RIS)return rx_pending?4:0;
 if(r==R_DATA){assert(rx_pending);rx_pending=false;return rx_byte;}
 return regs[r];
}
void mock_spi_write(unsigned r,uint32_t v){regs[r]=v;}
static void spi_preempt(void){
 assert(in_isr);mock_gpio0.DATA=0x22;
#ifdef K8_BT_C1
 if(transmitting){mock_gpio0.DATA=0x20;for(unsigned i=0;i<3;++i){rx_byte=0;rx_pending=true;Vector58();assert(!rx_pending);}return;}
#endif
 const uint8_t frame[]={0xB6,0x51,0x78};
 for(unsigned i=0;i<3;++i){rx_byte=frame[i];rx_pending=true;Vector58();assert(!rx_pending);}
}
static void drain(void){
 const uint8_t frame[]={0xB6,0x51,0x78};uint16_t entry;
 for(unsigned i=0;i<3;++i){assert(bt_spi_take(&entry));assert((uint8_t)entry==frame[i]);}
 assert(!bt_spi_take(&entry));
}
static unsigned scans[6],period_on,period_off,updates,unexpected_locks;
static const uint32_t allowed=(1u<<0)|0xFFFF00u;
void chSysLockFromISR(void){++unexpected_locks;assert(!in_isr);}
void chSysUnlockFromISR(void){++unexpected_locks;assert(!in_isr);}
uint32_t __get_PRIMASK(void){assert(in_isr);return 0;}
void pwmStart(PWMDriver *p,const PWMConfig *c){
 assert(!in_isr);p->config=c;uint32_t enabled=0;
 for(unsigned i=0;i<24;++i)if(c->channels[i].mode)enabled|=1u<<i;
 assert(enabled==allowed && c->channels[0].pfpamsk==1);
}
void pwmEnablePeriodicNotification(PWMDriver *p){(void)p;assert(!in_isr);}
void pwmDisablePeriodicNotification(PWMDriver *p){(void)p;assert(!in_isr);}
void pwmDisableChannel(PWMDriver *p,unsigned c){(void)p;(void)c;assert(!in_isr);}
void pwmDisableChannelI(PWMDriver *p,unsigned c){assert(in_isr && (allowed&(1u<<c)));p->enabled&=~(1u<<c);}
void pwmEnableChannelI(PWMDriver *p,unsigned c,unsigned w){assert(in_isr && c<24 && (allowed&(1u<<c)) && w<=255);p->enabled|=1u<<c;++updates;}
void pwmEnablePeriodicNotificationI(PWMDriver *p){(void)p;assert(in_isr);++period_on;}
void pwmDisablePeriodicNotificationI(PWMDriver *p){(void)p;assert(in_isr);++period_off;spi_preempt();}
void pwm_lld_change_counter(PWMDriver *p,unsigned c){(void)p;assert(in_isr && c==0xFFFF);}
void setPinOutput(pin_t p){assert(!in_isr);assert(p>=B13);}
void writePinLow(pin_t p){assert(p>=B13);}
void writePinHigh(pin_t p){assert(in_isr && p>=B13);}
void matrix_scan_keys(matrix_row_t *raw,uint8_t row){assert(in_isr && raw==raw_matrix && row<6);++scans[row];}
int main(void){
 memset(&g_led_config,255,sizeof(g_led_config));
 /* Sparse holes exercise the old led_state[255] bug under ASan. */
 for(unsigned row=0;row<6;++row)for(unsigned col=0;col<17;col+=2)g_led_config.matrix_co[row][col]=(row*9+col/2)%87;
 for(unsigned i=0;i<87;++i)led_state[i]=(RGB){255,127,63};
 SN32F24xB_init();assert(PWMD1.config);bt_spi_init(0);bt_spi_task(1);
 in_isr=true;
 for(unsigned i=0;i<54;++i){rgb_callback(&PWMD1);in_isr=false;drain();in_isr=true;}
 assert(!unexpected_locks && period_on==54 && period_off==54 && updates);
 for(unsigned i=0;i<6;++i)assert(scans[i]==9);
 memset(led_state,0,sizeof(RGB)*87);
 for(unsigned i=0;i<18;++i){rgb_callback(&PWMD1);in_isr=false;drain();in_isr=true;}
 in_isr=false;bt_spi_stats_t stats;bt_spi_stats(&stats);assert(stats.irq==216 && stats.rx_bytes==216 && !stats.fifo_errors && !stats.ring_overflow);
 assert(!PWMD1.enabled); /* software RGB-off keeps scan callback alive */
#ifdef K8_BT_C1
 mock_gpio0.DATA=0x20;mock_gpio3.DATA=0x30;
 bt_spi_c1_task(10000,true);bt_spi_c1_task(10300,true);
 assert(bt_spi_c1_request(10301,true,true,
#ifdef K8_BT_C3B_RGB_TX_ENABLED
 false
#else
 true
#endif
 ));
#ifdef K8_BT_RGB_TX_LOAD
 bt_load_start(10301,1,true);
 for(unsigned i=0;i<87;++i)led_state[i]=(RGB){255,127,63};
#endif
 bt_spi_task(10301);
 transmitting=true;in_isr=true;rgb_callback(&PWMD1);in_isr=false;transmitting=false;
 bt_c1_diag_t d;bt_spi_c1_diag(&d);assert(d.status==C1_COMPLETE && d.queued==3 && d.clocked==3);
 assert(regs[R_CTRL0]==0x70D);bt_spi_c1_task(10302,true);
#ifdef K8_BT_RGB_TX_LOAD
 uint32_t load[5];bt_load_page(0,load);assert(load[2]&LOAD_TX);assert(load[3]==3);
 bt_load_task(11302,1,true,true,true);bt_load_page(1,load);assert(load[0]==1); /* callback completed after TX */
#endif
 bt_spi_stats(&stats);assert(stats.irq==219 && !stats.fifo_errors && !unexpected_locks);
#endif
 puts("RGB coexist: actual callback uses I-only PWM, no RTOS locks, all key rows scanned, sparse NO_LED safe, RGB-off dark passed");
}
