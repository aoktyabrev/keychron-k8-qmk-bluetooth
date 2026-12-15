#pragma once
#include "quantum.h"
typedef struct { volatile uint32_t DATA,MODE,CFG,BSET,BCLR; } test_gpio_t;
typedef struct { volatile uint32_t CTRL0,IE; } test_spi_t;
typedef struct { volatile uint32_t TMRCTRL,MCTRL3; } test_timer_t;
typedef struct { volatile uint32_t AHBCLKEN; } test_clock_t;
typedef struct { volatile uint32_t CFG; } test_wdt_t;
typedef struct { volatile uint32_t ISER[1]; } test_nvic_t;
typedef struct { unsigned enabled; } PWMDriver;
extern test_gpio_t gpio;extern test_spi_t spi;extern test_timer_t pwm;
extern test_clock_t clock_;extern test_wdt_t wdt;extern test_nvic_t nvic;
extern PWMDriver PWMD1;
#define SN_GPIO0 (&gpio)
#define SN_SPI0 (&spi)
#define SN_CT16B1 (&pwm)
#define SN_SYS1 (&clock_)
#define SN_WDT (&wdt)
#define NVIC (&nvic)
#define SPI0_IRQn 6
#define CT16B1_IRQn 16
void nvicDisableVector(unsigned irq);
void NVIC_EnableIRQ(unsigned irq);
void pwmDisablePeriodicNotificationI(PWMDriver *driver);
void pwm_lld_change_counter(PWMDriver *driver,uint32_t value);
uint32_t __get_PRIMASK(void);
void __disable_irq(void);
void __set_PRIMASK(uint32_t value);
