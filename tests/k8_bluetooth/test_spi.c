/* Explicit FIFO/MMIO fixtures, not a cycle-accurate SN32/Cypress simulation. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bt_spi_sn32.h"
#include "bt_hal.h"
mock_gpio_t mock_gpio0,mock_gpio3;
mock_sys_t mock_sys;
static uint32_t regs[9],words[256];
static uint8_t fifo[32];
static unsigned n,word_count,writes,locks,irq_enabled;
static bool stuck;
void chSysLock(void){++locks;}
void chSysUnlock(void){assert(locks);--locks;}
void nvicDisableVector(unsigned irq){assert(irq==6);irq_enabled=0;}
void nvicEnableVector(unsigned irq,unsigned p){assert(irq==6 && p==0);irq_enabled=1;}
void NVIC_ClearPendingIRQ(unsigned irq){assert(irq==6);}
uint32_t mock_spi_read(unsigned r) {
    if(r==R_CTRL0 && !stuck)regs[r]&=~0xC0u; /* documented FIFO-reset self-clear assumption */
    if(r==R_STAT)return regs[r] | (n?0:4);
    if(r==R_RIS)return regs[r] | (n?4:0);
    if(r==R_DATA){assert(n);uint8_t b=fifo[0];memmove(fifo,fifo+1,--n);return b;}
    return regs[r];
}
void mock_spi_write(unsigned r,uint32_t v) {
    ++writes;regs[r]=v;
    if(r==R_IC)regs[R_RIS]=0;
    if(r==R_CTRL0 && (v&0xC0))n=0;
    if(r==R_DATA){assert(word_count<256);words[word_count++]=v;}
}
void bt_debug_frame(bool tx,const bt_frame_t *f){(void)tx;(void)f;}
void bt_debug_event(uint8_t c,uint8_t v){(void)c;(void)v;}
#if K8_BLUETOOTH_STAGE >= 2
void Vector58(void);
static void receive(uint8_t b){fifo[n++]=b;Vector58();assert(!locks);}
#endif
int main(void) {
    mock_gpio0.MODE=0xA5A5;mock_gpio0.CFG=0xA5A5A5A5;mock_gpio0.DATA=0x22;
    uint32_t mode=mock_gpio0.MODE,cfg=mock_gpio0.CFG;
    bt_spi_init(0);bt_spi_task(1);assert(!locks);
#if K8_BLUETOOTH_STAGE == 1
    bt_spi_reinit(2);bt_spi_off();assert(!writes && !irq_enabled && !mock_sys.AHBCLKEN);
    assert(mock_gpio0.MODE==mode && mock_gpio0.CFG==cfg);
    puts("Stage A: no SPI/clock/NVIC/GPIO configuration writes");
#else
    assert((mock_gpio0.MODE&~0x3Fu)==(mode&~0x3Fu));assert((mock_gpio0.CFG&~0xFFFu)==(cfg&~0xFFFu));
    assert((mock_gpio0.MODE&0x3F)==1);assert(!(mock_gpio0.CFG&0xFFF));assert(irq_enabled);
    assert(regs[R_CTRL1]==0 && regs[R_CLKDIV]==2 && regs[R_IE]==5);
# if K8_BLUETOOTH_STAGE == 2
    assert(regs[R_CTRL0]==0x70D);assert(!word_count);
    bt_frame_t f;bt_encode_command(&f,BT_CMD_BATTERY);assert(!bt_spi_ops.start(&f));
# else
    assert(regs[R_CTRL0]==0x709);
    mock_gpio0.DATA=0x20;bt_frame_t f;bt_encode_command(&f,BT_CMD_BATTERY);
    assert(bt_spi_ops.start(&f));bt_spi_task(2);assert(word_count==1 && words[0]==0xA6);
    receive(0);receive(0);receive(0);
    assert(word_count==3 && words[1]==0x51 && words[2]==0x61);
    assert(bt_spi_ops.poll()==BT_HW_DONE);
    bt_spi_stats_t s;bt_spi_stats(&s);assert(s.tx_complete==1 && s.tx_bytes==3);
    assert(bt_spi_ops.start(&f));bt_spi_task(3);mock_gpio0.DATA=0x22;receive(0xB6);
    assert(bt_spi_ops.poll()==BT_HW_FAULT);bt_spi_stats(&s);assert(s.direction_errors==1);
    bt_spi_reinit(4);bt_spi_task(4);mock_gpio0.DATA=0x20;
    assert(bt_spi_ops.start(&f));bt_spi_task(4);fifo[n++]=0;fifo[n++]=0;Vector58();
    assert(bt_spi_ops.poll()==BT_HW_FAULT); /* underflow risk detected */
    bt_spi_reinit(5);bt_spi_task(5);
# endif
    mock_gpio0.DATA=0x22;receive(0xB1);receive(7);
    uint16_t entry;assert(bt_spi_take(&entry) && entry==0x1B1);assert(bt_spi_take(&entry) && entry==7);
    assert(!bt_spi_take(&entry));
    for(unsigned i=0;i<33;++i)receive(0xB6);
    bt_spi_stats_t s2;bt_spi_stats(&s2);assert(s2.ring_overflow==1 && !regs[R_IE]);
    bt_spi_reinit(10);bt_spi_task(10);regs[R_RIS]=1;Vector58();
    bt_spi_stats(&s2);assert(s2.fifo_errors && !regs[R_IE]);
    stuck=true;bt_spi_reinit(20);bt_spi_task(24);bt_spi_task(25);
    bt_spi_stats(&s2);assert(s2.reset_timeouts==1 && bt_spi_ops.poll()==BT_HW_FAULT);
    puts("SPI fixtures: slave setup, FIFO, bounded IRQ, direction, overflow and reset deadline passed");
#endif
    return 0;
}
