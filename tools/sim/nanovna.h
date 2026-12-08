/*
 * PC simulator stand-in for the firmware's nanovna.h: just what ss_ui.c and
 * the stock font files need, so the real screen code can be rendered on a PC
 * (layout checks and screenshots). Build with -DTINYSA4 for the Ultra.
 * GPL v3 or later, like the rest of the firmware.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>

#ifdef TINYSA4
#define LCD_WIDTH  480
#define LCD_HEIGHT 320
typedef uint64_t freq_t;
extern freq_t NORMAL_MAX_FREQ;
#define MAX_LOW_OUTPUT_FREQ ((freq_t)1130000000)
#define __UI_OFF__
extern bool ui_off;
#else
#define LCD_WIDTH  320
#define LCD_HEIGHT 240
typedef uint32_t freq_t;
#define DEFAULT_MAX_FREQ 350000000
#endif
#define VERSION "sim"

typedef uint16_t pixel_t;
#define RGB565(r,g,b)  ( (((g)&0x1c)<<11) | (((b)&0xf8)<<5) | ((r)&0xf8) | (((g)&0xe0)>>5) )
#define SPI_BUFFER_SIZE 2048
extern pixel_t spi_buffer[SPI_BUFFER_SIZE];
extern pixel_t foreground_color, background_color;
void ili9341_bulk(int x, int y, int w, int h);
void ili9341_fill(int x, int y, int w, int h);
void ili9341_set_background(uint16_t idx);
void ili9341_clear_screen(void);
void ili9341_drawstring_7x13(const char *s, int x, int y);
void ili9341_drawstring_10x14(const char *s, int x, int y);
int  ili9341_drawstring_size(const char *s, int x, int y, uint8_t size, int x_max);
#define LCD_BG_COLOR 0

extern const uint8_t x7x11b_bits[];
extern const uint8_t x10x14_bits[];
#define _BMP8(d)  ((d)&0xFF)
#define _BMP16(d) (((d)>>8)&0xFF), ((d)&0xFF)
#define bFONT_START_CHAR   0x16
#define bFONT_GET_HEIGHT     11
#define bFONT_GET_DATA(ch)   (  &x7x11b_bits[(ch-bFONT_START_CHAR)*bFONT_GET_HEIGHT])
#define bFONT_GET_WIDTH(ch)  (8-(x7x11b_bits[(ch-bFONT_START_CHAR)*bFONT_GET_HEIGHT]&7))
#define wFONT_START_CHAR   0x16
#define wFONT_MAX_WIDTH      12
#define wFONT_GET_HEIGHT     14
#define wFONT_STR_HEIGHT     16
#define wFONT_GET_DATA(ch)   (   &x10x14_bits[(ch-wFONT_START_CHAR)*2*wFONT_GET_HEIGHT  ])
#define wFONT_GET_WIDTH(ch)  (14-(x10x14_bits[(ch-wFONT_START_CHAR)*2*wFONT_GET_HEIGHT+1]&0x7))

int plot_printf(char *str, int size, const char *fmt, ...);

// Analyzer
enum { M_LOW, M_HIGH, M_GENLOW, M_GENHIGH };
enum { MO_NONE, MO_AM, MO_NFM };
enum { S_OFF = 0, S_ON = 1, S_AUTO_OFF = 2, S_AUTO_ON = 3 };
enum { ST_START, ST_STOP, ST_CENTER, ST_SPAN };
#define U_DBM 0
#define SWEEP_ENABLE    0x01
#define SWEEP_CALIBRATE 0x04
#define SWEEP_SELFTEST  0x08
#define POINTS_COUNT 450
extern uint8_t sweep_mode;
extern int sweep_points;
extern float actual_t[POINTS_COUNT];
extern freq_t maxFreq;
extern bool dirty;
extern uint8_t in_selftest;
typedef struct { uint8_t mute; int test, test_argument; } setting_t;
extern setting_t setting;
typedef struct { uint32_t dummy; int8_t ultra; } config_t;
extern config_t config;
freq_t getFrequency(uint16_t i);
void reset_settings(int m);
void set_unit(int u);
void set_external_gain(float g);
void set_extra_lna(int t);
void set_sweep_frequency(int type, freq_t f);
void set_attenuation(float a);
void set_auto_attenuation(void);
void set_spur(int v);
void set_level(float l);
float level_min(void);
float level_max(void);
void set_modulation(int m);
int config_save(void);
void clear_all_config_prop_data(void);
void NVIC_SystemReset(void);
void pwm_start(int f);
void pwm_stop(void);
void touch_cal_exec(void);
void ui_mode_normal(void);

// UI plumbing
#define REDRAW_FREQUENCY  (1<<1)
#define REDRAW_CAL_STATUS (1<<2)
#define REDRAW_BATTERY    (1<<4)
#define REDRAW_AREA       (1<<5)
extern uint16_t redraw_request;
#define OP_LEVER 1
#define OP_TOUCH 2
extern volatile uint8_t operation_requested;
#define EVT_BUTTON_SINGLE_CLICK 0x01
#define EVT_BUTTON_DOWN_LONG    0x04
#define EVT_UP   0x10
#define EVT_DOWN 0x20
#define EVT_TOUCH_PRESSED 2
int btn_check(void);
int btn_wait_release(void);
int touch_check(void);
void touch_position(int *x, int *y);
void touch_wait_release(void);
void touch_start_watchdog(void);
#define chSysLock()
#define chSysUnlock()
