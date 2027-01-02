/*
 * SpecStik PC simulator: runs the real screen code (ss_ui.c) against a
 * frame buffer and writes one PPM image per screen, with made-up sweep
 * data. Used for layout checks and the README screenshots.
 *
 *   make -C tools/sim      (see Makefile there)
 *
 * GPL v3 or later, like the rest of the firmware.
 */
#include "nanovna.h"
#include <stdlib.h>

pixel_t spi_buffer[SPI_BUFFER_SIZE];
pixel_t foreground_color, background_color;
static pixel_t fb[LCD_WIDTH * LCD_HEIGHT];
static int overflow;                       // drawing outside the screen
static int fbw = LCD_WIDTH, fbh = LCD_HEIGHT;   // swapped in portrait

static void put(int x, int y, pixel_t c) {
  if (x < 0 || y < 0 || x >= fbw || y >= fbh) { overflow++; return; }
  fb[y * fbw + x] = c;
}
void ili9341_portrait(uint8_t on) { fbw = on ? LCD_HEIGHT : LCD_WIDTH; fbh = on ? LCD_WIDTH : LCD_HEIGHT; }
void ili9341_bulk(int x, int y, int w, int h) { for (int i = 0; i < w * h; i++) put(x + i % w, y + i / w, spi_buffer[i]); }
void ili9341_fill(int x, int y, int w, int h) { for (int i = 0; i < w * h; i++) put(x + i % w, y + i / w, background_color); }
void ili9341_set_background(uint16_t idx) { (void)idx; background_color = 0; }
void ili9341_clear_screen(void) { memset(fb, 0, sizeof fb); }
int plot_printf(char *str, int size, const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); int n = vsnprintf(str, size, fmt, ap); va_end(ap); return n;
}

// Analyzer stand-ins
uint8_t sweep_mode;
int sweep_points = POINTS_COUNT;
float actual_t[POINTS_COUNT];
freq_t maxFreq = 800000000;
#ifdef TINYSA4
freq_t NORMAL_MAX_FREQ = 800000000;
bool ui_off;
#endif
bool dirty;
uint8_t in_selftest;
setting_t setting;
config_t config;
uint16_t redraw_request;
volatile uint8_t operation_requested;
static freq_t f0 = 144000000, f1 = 148000000;
freq_t getFrequency(uint16_t i) { return (freq_t)(f0 + (uint64_t)(f1 - f0) * i / (sweep_points - 1)); }
void reset_settings(int m) { (void)m; }
void set_unit(int u) { (void)u; }
void set_external_gain(float g) { (void)g; }
void set_extra_lna(int t) { (void)t; }
void set_sweep_frequency(int type, freq_t f) {
  static freq_t c, s;
  if (type == ST_START) f0 = f; else if (type == ST_STOP) f1 = f;
  else { if (type == ST_CENTER) c = f; else s = f; if (s) { f0 = c - s / 2; f1 = c + s / 2; } }
}
void set_attenuation(float a) { (void)a; }
void set_auto_attenuation(void) {}
void set_spur(int v) { (void)v; }
void set_level(float l) { (void)l; }
float level_min(void) { return -115; }
float level_max(void) { return -10; }
void set_modulation(int m) { (void)m; }
int config_save(void) { return 0; }
void clear_all_config_prop_data(void) {}
void NVIC_SystemReset(void) {}
void pwm_start(int f) { (void)f; }
void pwm_stop(void) {}
void touch_cal_exec(void) {}
void ui_mode_normal(void) {}
void set_RBW(uint32_t rbw_x10) { (void)rbw_x10; }
void set_refer_output(int v) { (void)v; }
void set_10mhz(freq_t f) { (void)f; }
float set_actual_power(float level) { (void)level; return 0; }
void enter_dfu(void) {}
int16_t adc_vbat_read(void) { return 4000; }
void update_min_max_freq(void) {}
void lcd_setBrightness(uint16_t b) { (void)b; }
#ifdef TINYSA4
freq_t ULTRA_MAX_FREQ = 4350000000ULL;
#endif
void touch_draw_test(void) {}
const char *get_hw_version_text(void) { return "V0.4.5.1"; }
marker_t markers[4];
int btn_check(void) { return 0; }
int btn_wait_release(void) { return 0; }
int touch_check(void) { return 0; }
void touch_position(int *x, int *y) { *x = *y = 0; }
void touch_wait_release(void) {}
void touch_start_watchdog(void) {}

#include "../../ss_ui.c"

// Made-up spectrum: noise plus carriers (MHz, dBm)
static void spectrum(const float *mhz, const float *dbm, int n) {
  srand(1);
  for (int i = 0; i < sweep_points; i++) {
    float f = getFrequency(i) / 1e6f, v = -102.0f + (rand() % 60) / 10.0f;
    for (int k = 0; k < n; k++) {
      float d = (f - mhz[k]) / ((f1 - f0) / 1e6f / 150.0f);
      float s = dbm[k] - 6.0f * d * d;
      if (s > v) v = s;
    }
    actual_t[i] = v;
  }
}

static void save(const char *dir, const char *name) {
  char path[256];
  snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  fprintf(f, "P6\n%d %d\n255\n", fbw, fbh);
  for (int i = 0; i < LCD_WIDTH * LCD_HEIGHT; i++) {
    uint16_t v = fb[i]; v = (uint16_t)((v >> 8) | (v << 8));   // LCD byte order -> RGB565
    uint8_t rgb[3] = {(uint8_t)((v >> 11) << 3), (uint8_t)(((v >> 5) & 63) << 2), (uint8_t)((v & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("%-14s %s\n", name, overflow ? "DRAWS OFF SCREEN" : "ok");
  overflow = 0;
}

// Taps on the keypad, through the same path as a finger: key i of the 4 x 4 grid (see scr_keypad and ss_grid)
static void kp_tap(int i) {
  S.dirty = true; ss_render();                           // first, so the sizes are those of the way the screen is turned
  int y0 = S_TOP + LINE_H(T_BIG), gw = (SW - S_PAD) / 4, gh = (SH - y0) / 4;
  ss_hit(S_PAD + (i % 4) * gw + (gw - S_PAD) / 2, y0 + (i / 4) * gh + (gh - S_PAD) / 2);
}
static void kp_taps(const char *t) {
  static const char keys[] = "789\x01" "456-" "123." "0";
  for (; *t; t++) kp_tap((int)(strchr(keys, *t) - keys));
}

static void show(const char *dir, const char *name) {
  S.dirty = true;
  ss_render();
  save(dir, name);
}

int main(int argc, char **argv) {
  config.input_is_calibrated = 1; config._brightness = 80;
  const char *dir = argc > 1 ? argv[1] : ".";
  ss_start();
  show(dir, "01-home");
  ss_set_theme(1); show(dir, "01b-home-dt");
  ss_set_theme(2); show(dir, "01c-home-night");
  ss_set_theme(4); show(dir, "01d-home-phosphor");
  ss_set_theme(3); show(dir, "01e-home-cb-safe");
  ss_set_theme(0);
#ifdef TINYSA4
  SS_CFG[0] = 12; SS_CFG[1] = 50; SS_CFG[2] = 1;
  ss_go(SC_TX_REPEAT); show(dir, "02a-tx-repeat");
#endif
  S.focus = 0;
  ss_go(SC_TX_POWER); show(dir, "02-tx-power");
  S.power = 1; S.atten = 50; ss_go(SC_TX_ATTEN); show(dir, "03-tx-atten");
  S.atten = 50.5f; ss_go(SC_TX_ATTEN); show(dir, "03b-tx-atten-half"); S.atten = 50;
  S.bfor = BF_TX; S.grp = 1; ss_go(SC_BANDS); show(dir, "04-bands");
  S.band = 11; ss_go(SC_TX_READY); show(dir, "05-tx-ready");
#ifndef TINYSA4
  S.band = 13; ss_go(SC_TX_READY); show(dir, "05b-tx-ready-high");
  S.band = 11;
#endif
  // TX Check live: 5 W on 146.52 MHz through 50 dB
  ss_go(SC_TX_LIVE);
  S.fund = 36.9f; S.ffund = 146520000; S.h[0] = -27.0f; S.h[1] = -31.0f; S.atten = 50;
#ifdef TINYSA4
  S.h[2] = -35.0f; S.h[3] = -38.0f;
#endif
  show(dir, "06-tx-live");
#ifdef TINYSA4
  S.h[3] = -300.0f;                                      // one out of range, to show that case too
#endif
  S.h[1] = -5.0f; show(dir, "06b-tx-fail");
  { uint8_t ob = S.band; for (int i = 0; i < SS_BANDS; i++) if (!strcmp(ss_bands[i].name, "70cm")) S.band = i;
    float oh[SS_HARM]; memcpy(oh, S.h, sizeof oh); uint32_t of = S.ffund;
    S.ffund = 446000000; S.fund = 36.9f; for (int k = 0; k < SS_HARM; k++) S.h[k] = -20.0f - 3 * k;
    S.lastv = 99; ss_go(SC_TX_LIVE); S.newdata = true; show(dir, "06d-tx-70cm-guide");
    S.h[0] = -12.0f; S.lastv = 99; ss_go(SC_TX_LIVE); show(dir, "06e-tx-70cm-above-guide");
    memcpy(S.h, oh, sizeof oh); S.ffund = of; S.band = ob; }
  // harmonics lost in the noise (#27): one below a floor that is inside the limit, one that can't be judged; then none seen
  { float oh[SS_HARM]; memcpy(oh, S.h, sizeof oh);
    S.h[0] = -27.0f; S.h[SS_HARM - 1] = 0.0f; S.hweak = (uint8_t)(1 << (SS_HARM - 1)) | 1;
    S.lastv = 99; ss_go(SC_TX_LIVE); S.newdata = true; show(dir, "06f-tx-in-the-noise");
    for (int k = 0; k < SS_HARM; k++) S.h[k] = 0.0f; S.hweak = 15;
    S.lastv = 99; ss_go(SC_TX_LIVE); S.newdata = true; show(dir, "06g-tx-none-seen");
    S.hweak = 0; memcpy(S.h, oh, sizeof oh);
    // a carrier that is there but too weak for this screen (#28)
    float of = S.fund; S.fund = -17.0f; S.weak = 1; S.lastv = 99; ss_go(SC_TX_LIVE); S.newdata = true; show(dir, "06h-tx-too-weak");
    S.weak = 0; S.fund = of; }
  { uint8_t ob = S.band; S.band = SS_BANDS; strcpy(ss_cname, "462.600 MHz"); ss_custom.lo = 462100; ss_custom.hi = 463100;
    S.ffund = 462600000; S.lastv = 99; ss_go(SC_TX_LIVE); S.newdata = true; show(dir, "06c-tx-custom"); S.band = ob; }
#ifdef TINYSA4
  S.h[3] = -38.0f;
#endif
  S.h[1] = -31.0f;
  S.fund = 52.0f; show(dir, "07-tx-danger");
  S.fund = 36.9f;
  // Band Scan 2m
  float m[] = {146.52f, 145.15f, 147.06f}, d[] = {-38.0f, -71.0f, -64.0f};
  set_sweep_frequency(ST_START, 143800000); set_sweep_frequency(ST_STOP, 148200000);
  spectrum(m, d, 3);
  S.bfor = BF_SCAN; S.peak = -38.0f; ss_go(SC_SCAN); S.mark = ss_peak(false); show(dir, "08-band-scan");
  // Is It Real?
  S.fmark = 145150000; S.verdict = RV_OVERLOAD; S.step = 3; ss_go(SC_REAL); show(dir, "09-is-it-real");
  S.verdict = RV_REAL; S.fmark = 146520000; show(dir, "10-real-signal");
  // Generator
  S.band = 9; S.gf = 28400000; S.glevel = 9; S.gon = 1; S.gmod = 1; ss_go(SC_GEN); show(dir, "11-signal-gen");
  S.gtyped = 1; S.gdbm = -47.5f; ss_go(SC_GEN); show(dir, "11b-signal-gen-typed");
  { // + and - step a typed level by 1 dB and stop at the limits (#40)
    float lo = level_min(), hi = level_max();
    S.gdbm = -47.5f; S.gdbm -= 1.0f; ss_gen_apply(); printf("typed -47.5, minus: %.1f\n", S.gdbm);
    S.gdbm += 1.0f; S.gdbm += 1.0f; ss_gen_apply(); printf("then plus twice: %.1f\n", S.gdbm);
    S.gdbm = lo; S.gdbm -= 1.0f; ss_gen_apply(); printf("at floor %.1f, minus: %.1f\n", lo, S.gdbm);
    S.gdbm = hi; S.gdbm += 1.0f; ss_gen_apply(); printf("at top %.1f, plus: %.1f\n", hi, S.gdbm);
  }
  S.gtyped = 0;
  { freq_t of = S.gf; S.gf = 146520000; S.glevel = 1; ss_gen_apply(); ss_go(SC_GEN); show(dir, "11d-signal-gen-floor"); S.gf = of; S.glevel = 9; }
  S.kt = KT_GLEVEL; strcpy(S.kb, "-47.5"); S.kn = 5; ss_go(SC_KEYPAD); show(dir, "11c-keypad-level");
  { // the keypad by real taps (#40): OK with nothing typed puts the generator back on S-units; everywhere else it is Cancel
    int bad = 0;
#define KP_CHECK(what, cond) do { int ok_ = (cond); printf("keypad: %-52s %s\n", what, ok_ ? "ok" : "WRONG"); bad += !ok_; } while (0)
    S.gtyped = 0; S.glevel = 9; ss_go(SC_GEN);
    ss_keypad(KT_GLEVEL); kp_taps("-47.5"); kp_tap(15);
    KP_CHECK("type -47.5, OK: typed level -47.5", S.scr == SC_GEN && S.gtyped && S.gdbm > -47.6f && S.gdbm < -47.4f);
    ss_keypad(KT_GLEVEL); kp_tap(14);
    KP_CHECK("Cancel: the typed level stays", S.scr == SC_GEN && S.gtyped && S.gdbm > -47.6f && S.gdbm < -47.4f);
    ss_keypad(KT_GLEVEL); kp_tap(13); kp_tap(15);
    KP_CHECK("Clear, OK: back to S-units, S9", S.scr == SC_GEN && !S.gtyped && S.glevel == 9 && ss_gen_dbm() == -73.0f);
    S.gtyped = 1; S.gdbm = -47.5f; ss_keypad(KT_GLEVEL); kp_tap(15);
    KP_CHECK("OK straight away: back to S-units", S.scr == SC_GEN && !S.gtyped);
    S.gtyped = 1; S.gdbm = -47.5f; ss_keypad(KT_GLEVEL); kp_taps("-"); kp_tap(15);
    KP_CHECK("only a minus sign, OK: back to S-units", S.scr == SC_GEN && !S.gtyped);
    S.gtyped = 1; S.gdbm = -47.5f; ss_keypad(KT_GLEVEL); kp_taps("60"); kp_tap(3); kp_tap(3); kp_tap(15);
    KP_CHECK("type 60, Del, Del, OK: back to S-units", S.scr == SC_GEN && !S.gtyped);
    ss_keypad(KT_GLEVEL); kp_taps("-200"); kp_tap(15);
    KP_CHECK("type -200, OK: held at the lowest level", S.scr == SC_GEN && S.gtyped && S.gdbm == level_min());
    S.gtyped = 0;
    { freq_t f0 = S.mf0, f1 = S.mf1;
      ss_keypad(KT_START); kp_tap(15);
      KP_CHECK("start frequency, empty OK: nothing changes", S.scr == SC_MAN_SETUP && S.mf0 == f0 && S.mf1 == f1);
      ss_keypad(KT_STOP); kp_tap(13); kp_tap(15);
      KP_CHECK("stop frequency, Clear, OK: nothing changes", S.scr == SC_MAN_SETUP && S.mf0 == f0 && S.mf1 == f1); }
    { float a = S.atten; ss_keypad(KT_ATTEN); kp_tap(15);
      KP_CHECK("pads, empty OK: nothing changes", S.scr == SC_TX_ATTEN && S.atten == a); }
    printf("keypad: %s\n", bad ? "FAILED" : "all ok");
  }
  // RFI Hunt
  set_sweep_frequency(ST_START, 1000000); set_sweep_frequency(ST_STOP, 30000000);
  float m2[] = {7.08f, 14.2f}, d2[] = {-61.0f, -79.0f};
  spectrum(m2, d2, 2);
  S.hrange = 0; S.peak = -70.0f; S.maxhold = -55.0f; ss_go(SC_HUNT); S.newdata = true; show(dir, "12-rfi-hunt");
  ss_go(SC_HUNT_RANGE); show(dir, "12a-noise-ranges");
  S.hscr = SC_TX_LIVE; ss_go(SC_HELP); show(dir, "25-help");
  SS_CFG[3] |= 0x40; S.hscr = SC_TX_LIVE; ss_go(SC_HELP); show(dir, "25b-help-landscape"); SS_CFG[3] &= ~0x60;
  ss_go(SC_SETTINGS); show(dir, "13-settings");
  SS_CFG[3] |= 0x40; ss_go(SC_HOME); show(dir, "13e-home-landscape");
  ss_go(SC_SETTINGS); show(dir, "13f-settings-landscape");
  ss_go(SC_GROUPS); show(dir, "13g-groups-landscape");
  S.bfor = BF_SCAN; ss_go(SC_HUNT); show(dir, "13h-hunt-landscape");
#ifdef TINYSA4
  SS_CFG[3] &= ~0x60; ss_go(SC_EXPERT); show(dir, "13i-expert-ask");
#endif
  SS_CFG[3] &= ~0x60;
  ss_set_theme(1); show(dir, "13c-settings-dt");
  S.fund = 36.9f; ss_go(SC_TX_LIVE); show(dir, "13d-dt-verdict"); ss_set_theme(0);
  ss_go(SC_HEALTH); show(dir, "13b-calibrate");
  ss_open_band_list(BF_SCAN, SC_HOME); show(dir, "08a-band-groups");
  S.grp = 1; ss_go(SC_BANDS); show(dir, "08b-bands-vhf");
  S.bfor = BF_TX; S.grp = 2; ss_go(SC_BANDS); show(dir, "08c-bands-other");
  S.bfor = BF_REAL; S.manfor = 2; S.mf0 = 150000000; S.mf1 = 170000000; ss_go(SC_MAN_SETUP); show(dir, "09a-real-range");
  S.bfor = BF_SCAN; S.manfor = 0; S.grp = 0;
  ss_go(SC_HC_CAL); show(dir, "14-level-cal");
  S.reset_arm = 1; ss_go(SC_HC_RESET); show(dir, "15-factory-reset");
#ifdef TINYSA4
  ss_go(SC_ULTRA); show(dir, "16-ultra-mode");
#endif
  ss_go(SC_ABOUT); show(dir, "17-about");
  float m3[] = {98.1f, 145.2f, 222.0f}, d3[] = {-42.0f, -66.0f, -80.0f};
  S.minput = 0; ss_man_range(); set_sweep_frequency(ST_START, S.mf0); set_sweep_frequency(ST_STOP, S.mf1);
  spectrum(m3, d3, 3);
  S.peak = -42.0f; ss_go(SC_MANUAL); S.newdata = true; S.mark = ss_peak(false); show(dir, "18-manual");
  ss_go(SC_MAN_SETUP); show(dir, "19-manual-setup");
  ss_keypad(KT_START); strcpy(S.kb, "144.2"); S.kn = 5; show(dir, "20-keypad");
  ss_go(SC_DFU); show(dir, "23-dfu");
#ifdef SS_ONLY
  { float m4[] = {433.9f}, d4[] = {-33.4f};
    set_sweep_frequency(ST_START, SS_HIGH_MIN); set_sweep_frequency(ST_STOP, SS_HIGH_MAX); spectrum(m4, d4, 1); }
  ss_go(SC_CALH); S.newdata = true; show(dir, "21-level-cal-high");
  ss_go(SC_FREQCAL); show(dir, "22-frequency-cal");
  ss_handoff(SWEEP_SELFTEST);
  for (int i = 0; i < 12; i++) ss_test_result(i, i == 7 ? 2 : 1, i == 7 ? "Signal level " : "");
  save(dir, "24-self-test");
  ss_busy_done(); save(dir, "24b-self-test-done");
#endif
  return 0;
}
