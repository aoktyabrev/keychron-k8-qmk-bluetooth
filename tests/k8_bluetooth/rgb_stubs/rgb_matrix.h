#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define DRIVER_LED_TOTAL 87
#define LED_MATRIX_ROWS 6
#define LED_MATRIX_COLS 17
#define LED_MATRIX_ROWS_HW 18
#define LED_MATRIX_ROW_CHANNELS 3
#define RGB_MATRIX_LED_PROCESS_LIMIT 18
#define COL2ROW 1
#define ROW2COL 2
#define DIODE_DIRECTION COL2ROW
#define PWM_OUTPUT_DISABLED 0
#define PWM_OUTPUT_ACTIVE_LOW 1
#define LED_MATRIX_COL_PINS { A8,A9,A10,A11,A12,A13,A14,A15,B0,B1,B2,B3,B4,B5,B6,B7,B8 }
#define LED_MATRIX_ROW_PINS { C3,C1,C0,C6,C5,C4,C9,C8,C7,C12,C11,C10,B13,C14,C13,B14,B15,D3 }
#define A0 0
#define A1 1
#define A2 2
#define A3 3
#define A4 4
#define A5 5
#define A6 6
#define A7 7
#define A8 8
#define A9 9
#define A10 10
#define A11 11
#define A12 12
#define A13 13
#define A14 14
#define A15 15
#define B0 16
#define B1 17
#define B2 18
#define B3 19
#define B4 20
#define B5 21
#define B6 22
#define B7 23
#define B8 24
#define B9 25
#define B10 26
#define B11 27
#define B12 28
#define B13 29
#define B14 30
#define B15 31
#define C0 32
#define C1 33
#define C2 34
#define C3 35
#define C4 36
#define C5 37
#define C6 38
#define C7 39
#define C8 40
#define C9 41
#define C10 42
#define C11 43
#define C12 44
#define C13 45
#define C14 46
#define C15 47
#define D0 48
#define D1 49
#define D2 50
#define D3 51
#define D4 52
#define D5 53
#define D6 54
#define D7 55
#define D8 56
#define D9 57
#define D10 58
#define D11 59
#define D12 60
#define D13 61
#define D14 62
#define D15 63
typedef uint8_t pin_t;
typedef uint32_t matrix_row_t;
typedef struct { uint8_t r,g,b; } RGB;
typedef struct { uint8_t matrix_co[6][17]; } led_config_t;
extern led_config_t g_led_config;
typedef struct PWMDriver PWMDriver;
typedef struct { unsigned frequency,period;void (*callback)(PWMDriver *); struct {unsigned mode;void (*callback)(PWMDriver *);unsigned pfpamsk;}channels[24];unsigned extra;} PWMConfig;
struct PWMDriver { const PWMConfig *config; uint32_t enabled; };
extern PWMDriver PWMD1;
void pwmStart(PWMDriver *,const PWMConfig *);
void pwmEnablePeriodicNotification(PWMDriver *);
void pwmDisablePeriodicNotification(PWMDriver *);
void pwmEnablePeriodicNotificationI(PWMDriver *);
void pwmDisablePeriodicNotificationI(PWMDriver *);
void pwmDisableChannel(PWMDriver *,unsigned);
void pwmDisableChannelI(PWMDriver *,unsigned);
void pwmEnableChannelI(PWMDriver *,unsigned,unsigned);
void pwm_lld_change_counter(PWMDriver *,unsigned);
void writePinLow(pin_t);
void writePinHigh(pin_t);
void setPinOutput(pin_t);
void chSysLockFromISR(void);
void chSysUnlockFromISR(void);
uint32_t __get_PRIMASK(void);
typedef struct { uint8_t mode,enable;struct {uint8_t h,s,v;}hsv; } mock_rgb_config_t;
extern mock_rgb_config_t rgb_matrix_config;
#define RGB_MATRIX_SOLID_COLOR 1
#define RGB_MATRIX_CYCLE_ALL 6
#define RGB_MATRIX_OPENRGB_DIRECT 41
void rgb_matrix_disable_noeeprom(void);
void rgb_matrix_enable_noeeprom(void);
void rgb_matrix_mode_noeeprom(uint8_t);
void rgb_matrix_sethsv_noeeprom(uint16_t,uint8_t,uint8_t);
