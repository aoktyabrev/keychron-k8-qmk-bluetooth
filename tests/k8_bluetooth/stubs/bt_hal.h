#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct { volatile uint32_t DATA,MODE,CFG,BSET,BCLR; } mock_gpio_t;
typedef struct { volatile uint32_t AHBCLKEN; } mock_sys_t;
extern mock_gpio_t mock_gpio0,mock_gpio3;
extern mock_sys_t mock_sys;
#define SN_GPIO0 (&mock_gpio0)
#define SN_GPIO3 (&mock_gpio3)
#define SN_SYS1 (&mock_sys)
#define SPI0_IRQn 6
enum { R_CTRL0,R_CTRL1,R_CLKDIV,R_STAT,R_IE,R_RIS,R_IC,R_DATA,R_DFDLY };
uint32_t mock_spi_read(unsigned reg);
void mock_spi_write(unsigned reg,uint32_t value);
#define SPI_READ(r) mock_spi_read(R_##r)
#define SPI_WRITE(r,v) mock_spi_write(R_##r,v)
void chSysLock(void);
void chSysUnlock(void);
void nvicDisableVector(unsigned irq);
void nvicEnableVector(unsigned irq,unsigned priority);
void NVIC_ClearPendingIRQ(unsigned irq);
