/* SPDX-License-Identifier: GPL-2.0-or-later
 * Cable-only PG session: no timer/SPI ISR is allowed to span a PG stall.
 * GPIO0 bits0..5 temporarily use the hardware-verified A2 input/pull-up state.
 * Matrix pins and PFPA are never reconfigured. */
#include "profile_session.h"
#include "hal.h"
#include "ch.h"
#include "usb_main.h"
#include "matrix.h"
#include "action_util.h"
#include "factory_keys.h"
#include "bt_spi_sn32.h"
#include "bt_state.h"
#include "bt_stack_probe.h"
#include "sn32f24xb.h"
void shared_matrix_rgb_disable_leds(void);
void shared_matrix_rgb_disable_pwm(void);

extern bt_transport_t k8_bt_link;
extern bt_state_t k8_bt_state;
extern matrix_row_t raw_matrix[MATRIX_ROWS];
static volatile bool writing,cancelled;
void __real__usb_reset(USBDriver *usbp);
void __real__usb_suspend(USBDriver *usbp);
void __wrap__usb_reset(USBDriver *usbp) { if(writing)cancelled=true; __real__usb_reset(usbp); }
void __wrap__usb_suspend(USBDriver *usbp) { if(writing)cancelled=true; __real__usb_suspend(usbp); }
bool k8_profile_keys_up(void) {
    for(uint8_t i=0;i<MATRIX_ROWS;++i)if(raw_matrix[i] || matrix_get_row(i))return false;
    return !get_mods() && !get_weak_mods() && !has_anykey(keyboard_report) && k8_factory_idle();
}
bool k8_profile_cable(void) { return USB_DRIVER.state==USB_ACTIVE && !(bt_spi_pins()&0x80u); }
static bool session_safe(void) {
    return !cancelled && k8_profile_cable() && (bt_spi_pins()&0x23u)==0x23u &&
           !(SN_SYS1->AHBCLKEN&(1u<<12)) &&
           !(SN_SPI0->CTRL0&1u) && SN_SPI0->IE==0 && SN_CT16B1->TMRCTRL==0 &&
           !(SN_WDT->CFG&1u) && k8_profile_keys_up();
}
bool k8_profile_session_begin(profile_session_t *s) {
    s->open=false;
    if(!k8_profile_cable() || !k8_profile_keys_up() || !bt_stack_probe_sweeps() ||
       bt_stack_probe_unused(0)<256 || bt_stack_probe_unused(1)<512)return false;
    chSysLock();
    if(!k8_profile_cable() || (bt_spi_pins()&0x22u)!=0x22u || !bt_spi_storage_idle() || !(SN_SYS1->AHBCLKEN&(1u<<12)) ||
       !(SN_SPI0->CTRL0&1u) || k8_bt_link.active || k8_bt_link.count ||
       k8_bt_link.rx_length || k8_bt_state.route!=BT_ROUTE_USB || k8_bt_state.switching || (SN_WDT->CFG&1u)) {
        chSysUnlock();return false;
    }
    s->spi_ctrl=SN_SPI0->CTRL0;s->spi_ie=SN_SPI0->IE;
    s->gpio_mode=SN_GPIO0->MODE;s->gpio_cfg=SN_GPIO0->CFG;
    s->timer_ctrl=SN_CT16B1->TMRCTRL;s->timer_mctrl=SN_CT16B1->MCTRL3;
    s->nvic=NVIC->ISER[0];
    cancelled=false;writing=true;s->open=true;
    nvicDisableVector(SPI0_IRQn);SN_SPI0->IE=0;SN_SPI0->CTRL0=s->spi_ctrl&~1u;
    nvicDisableVector(CT16B1_IRQn);
    pwmDisablePeriodicNotificationI(&PWMD1);
    SN_CT16B1->TMRCTRL=0;
    shared_matrix_rgb_disable_leds();shared_matrix_rgb_disable_pwm();
    /* Release GPIO before raising its latch: never drive A0 request high. */
    SN_GPIO0->MODE&=~0x3Fu;SN_GPIO0->BSET=0x3Fu;
    SN_GPIO0->CFG=(SN_GPIO0->CFG&~0xFFFu)|0xAAAu;
    SN_SYS1->AHBCLKEN&=~(1u<<12); /* SPI clock off, as in the hardware-verified PG sequence. */
    bool safe=session_safe();chSysUnlock();
    if(!safe){k8_profile_session_end(s);return false;}
    return true;
}
void k8_profile_session_end(profile_session_t *s) {
    if(!s->open)return;
    chSysLock();
    SN_SYS1->AHBCLKEN|=1u<<12; /* SPIEN was cleared before clock-off. */
    /* Restore inactive LOW latch while A0 is still input, then direction. */
    SN_GPIO0->BCLR=1;
    SN_GPIO0->CFG=(SN_GPIO0->CFG&~0xFFFu)|(s->gpio_cfg&0xFFFu);
    SN_GPIO0->MODE=(SN_GPIO0->MODE&~0x3Fu)|(s->gpio_mode&0x3Fu);
    if(bt_spi_pins()&0x20u) {
        SN_SPI0->CTRL0=s->spi_ctrl;SN_SPI0->IE=s->spi_ie;
        if(s->nvic&(1u<<SPI0_IRQn))NVIC_EnableIRQ(SPI0_IRQn);
    } else {
        /* Do not enable SPI halfway through an external-master transaction.
         * Existing functional recovery waits for CS/BUSY idle, then reinitializes. */
        bt_spi_storage_defer_recovery();
    }
    pwm_lld_change_counter(&PWMD1,0xFFFF);
    SN_CT16B1->MCTRL3=s->timer_mctrl;
    SN_CT16B1->TMRCTRL=s->timer_ctrl;
    if(s->nvic&(1u<<CT16B1_IRQn))NVIC_EnableIRQ(CT16B1_IRQn);
    writing=false;s->open=false;chSysUnlock();
}
uint32_t k8_profile_read(uint32_t address) { return *(volatile const uint32_t *)(uintptr_t)address; }
stock_pg_result_t k8_profile_replace(void *context,uint32_t address,const uint32_t page[16]) {
    profile_session_t *s=context;
    uint32_t previous=__get_PRIMASK();__disable_irq();
    stock_pg_result_t result=STOCK_PG_BUSY;
    if(s->open && session_safe())result=stock_pg_replace64(&stock_pg_sn32_port,address,page,65536);
    __set_PRIMASK(previous);
    /* USB events pending during the hardware stall are visible after unlock.
     * The finished PG is never retried; subsequent pages stop on cancellation. */
    if(cancelled && result==STOCK_PG_OK)result=STOCK_PG_BUSY;
    return result;
}
