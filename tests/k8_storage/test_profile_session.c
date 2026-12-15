/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "profile_session.h"
#include "hal.h"
#include "usb_main.h"
#include "bt_state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
test_gpio_t gpio;test_spi_t spi;test_timer_t pwm;test_clock_t clock_;test_wdt_t wdt;test_nvic_t nvic;
PWMDriver PWMD1;USBDriver usb;
bt_transport_t k8_bt_link;bt_state_t k8_bt_state;
matrix_row_t raw_matrix[6];static report_keyboard_t report;report_keyboard_t *keyboard_report=&report;
static uint32_t mask;static bool idle=true,bt=false,cs=true,blank,deferred,inject_usb;
static unsigned pg_calls,real_usb_calls;static uint16_t margins[2]={732,1612};
static uint32_t sweeps=1;
static stock_pg_result_t pg_result=STOCK_PG_OK;
const stock_pg_port_t stock_pg_sn32_port={0,0};
void __wrap__usb_reset(USBDriver *);
void __wrap__usb_suspend(USBDriver *);
void __real__usb_reset(USBDriver *driver){++real_usb_calls;driver->state=2;}
void __real__usb_suspend(USBDriver *driver){++real_usb_calls;driver->state=3;}
void chSysLock(void){assert(mask==0);mask=1;}
void chSysUnlock(void){assert(mask==1);mask=0;}
uint32_t __get_PRIMASK(void){return mask;}
void __disable_irq(void){mask=1;}
void __set_PRIMASK(uint32_t v){mask=v;if(!mask && inject_usb){inject_usb=false;__wrap__usb_suspend(&usb);}}
void nvicDisableVector(unsigned n){assert(mask);nvic.ISER[0]&=~(1u<<n);}
void NVIC_EnableIRQ(unsigned n){assert(mask);nvic.ISER[0]|=1u<<n;}
void pwmDisablePeriodicNotificationI(PWMDriver *p){(void)p;assert(mask);pwm.MCTRL3&=~1u;}
void shared_matrix_rgb_disable_leds(void){assert(mask);blank=true;}
void shared_matrix_rgb_disable_pwm(void){assert(mask);PWMD1.enabled=0;}
void pwm_lld_change_counter(PWMDriver *p,uint32_t v){(void)p;assert(mask && v==65535);}
uint8_t get_mods(void){return report.mods;}
uint8_t get_weak_mods(void){return 0;}
bool k8_factory_idle(void){return true;}
matrix_row_t matrix_get_row(uint8_t r){return raw_matrix[r];}
uint8_t bt_spi_pins(void){return (bt?0x80:0)|(cs?0x20:0)|2u|((gpio.MODE&1)?0:1);}
bool bt_spi_storage_idle(void){assert(mask);return idle;}
void bt_spi_storage_defer_recovery(void){assert(mask);deferred=true;}
uint16_t bt_stack_probe_unused(uint8_t bank){return margins[bank];}
uint32_t bt_stack_probe_sweeps(void){return sweeps;}
stock_pg_result_t stock_pg_replace64(const stock_pg_port_t *p,uint32_t a,const uint32_t page[16],uint32_t polls){
    assert(p==&stock_pg_sn32_port && polls==65536 && page && a==0xF000);
    assert(mask==1 && !(spi.CTRL0&1) && spi.IE==0 && !(clock_.AHBCLKEN&(1u<<12)));
    assert(pwm.TMRCTRL==0 && blank && !PWMD1.enabled);
    assert((gpio.MODE&0x3F)==0 && (gpio.CFG&0xFFF)==0xAAA && gpio.BSET==0x3F);
    assert(!(nvic.ISER[0]&((1u<<6)|(1u<<16))));++pg_calls;return pg_result;
}
static void init(void){
    memset(&k8_bt_link,0,sizeof(k8_bt_link));memset(&k8_bt_state,0,sizeof(k8_bt_state));
    memset(raw_matrix,0,sizeof(raw_matrix));memset(&report,0,sizeof(report));
    gpio.MODE=0x12340001;gpio.CFG=0x5678A000;spi.CTRL0=0x70D;spi.IE=5;
    clock_.AHBCLKEN=0x1234100F;pwm.TMRCTRL=1;pwm.MCTRL3=0xABCD;
    nvic.ISER[0]=(1u<<6)|(1u<<16)|2;usb.state=4;wdt.CFG=0;PWMD1.enabled=0xFFFF;
    mask=0;idle=true;bt=false;cs=true;blank=deferred=inject_usb=false;pg_calls=0;pg_result=STOCK_PG_OK;
    margins[0]=732;margins[1]=1612;sweeps=1;
}
int main(void){
    profile_session_t session;uint32_t page[16]={0};
    init();assert(k8_profile_session_begin(&session));
    assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_OK && pg_calls==1 && mask==0);
    mask=1;assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_OK && mask==1);mask=0;
    k8_profile_session_end(&session);
    assert(!session.open && !mask && gpio.MODE==0x12340001 && gpio.CFG==0x5678A000 && gpio.BCLR==1);
    assert(spi.CTRL0==0x70D && spi.IE==5 && pwm.TMRCTRL==1 && pwm.MCTRL3==0xABCD);
    assert(clock_.AHBCLKEN==0x1234100F && nvic.ISER[0]==((1u<<6)|(1u<<16)|2));
    for(unsigned fail=0;fail<10;++fail){
        init();switch(fail){case 0:bt=true;break;case 1:usb.state=3;break;case 2:idle=false;break;
        case 3:k8_bt_link.count=1;break;case 4:wdt.CFG=1;break;case 5:raw_matrix[2]=8;break;
        case 6:margins[0]=255;break;case 7:margins[1]=511;break;case 8:cs=false;break;case 9:sweeps=0;break;}
        assert(!k8_profile_session_begin(&session) && !session.open && !mask && pg_calls==0);
        assert(gpio.MODE==0x12340001 && gpio.CFG==0x5678A000 && spi.CTRL0==0x70D && pwm.TMRCTRL==1);
    }
    init();assert(k8_profile_session_begin(&session));bt=true;
    assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_BUSY && pg_calls==0);bt=false;
    __wrap__usb_reset(&usb);usb.state=4;
    assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_BUSY && pg_calls==0);
    k8_profile_session_end(&session);
    init();assert(k8_profile_session_begin(&session));inject_usb=true;
    assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_BUSY && pg_calls==1 && !mask);
    usb.state=4;assert(k8_profile_replace(&session,0xF000,page)==STOCK_PG_BUSY && pg_calls==1);
    k8_profile_session_end(&session);
    init();assert(k8_profile_session_begin(&session));cs=false;k8_profile_session_end(&session);
    assert(deferred && !(spi.CTRL0&1) && spi.IE==0 && pwm.TMRCTRL==1 && !mask);
    assert(real_usb_calls==2);
    puts("Session PASS: actual C quiesce/restore, latch-before-direction policy, Cable/keys/stack/SPI gates, per-page PRIMASK, USB cancellation, CS-low deferred recovery; MMIO is modeled");
}
