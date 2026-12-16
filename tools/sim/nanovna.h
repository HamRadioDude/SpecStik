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
#define HIGH_MIN_FREQ_MHZ 240
#define HIGH_MAX_FREQ_MHZ 959
#define SS_ONLY                      // the Basic build is SpecStik only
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
void ili9341_read_memory(int x, int y, int w, int h, uint16_t *out);
#define LCD_BG_COLOR 0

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
typedef struct { uint32_t dummy; int8_t ultra; uint8_t _brightness, input_is_calibrated; } config_t;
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
void set_RBW(uint32_t rbw_x10);
void set_refer_output(int v);
void set_10mhz(freq_t f);
float set_actual_power(float level);
void enter_dfu(void);
int16_t adc_vbat_read(void);
void update_min_max_freq(void);
void lcd_setBrightness(uint16_t b);
#ifdef TINYSA4
#define __LCD_BRIGHTNESS__
extern freq_t ULTRA_MAX_FREQ;
#endif
void touch_draw_test(void);
const char *get_hw_version_text(void);
#define TRACE_ACTUAL 0
typedef struct { uint8_t trace; int16_t index; } marker_t;
extern marker_t markers[4];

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
