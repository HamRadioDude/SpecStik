/*
 * SpecStik: easy screens for the tinySA, for common ham radio jobs.
 *
 * Home, Check my radio (watts + harmonics), Is it real?, Scan a band,
 * Test a receiver (signal generator), Find noise (RFI hunt) and Fix /
 * calibrate, in three colour themes.
 *
 * Ultra (STM32F303, 480x320): SpecStik is added on top of the stock firmware.
 * "Expert" hands the screen to the stock menus, SPECSTIK in their top menu
 * comes back.
 *
 * Basic (STM32F072, 320x240): there is no room for both, so the build is
 * SpecStik only (SS_ONLY): the stock screens are cut loose in ui.c and plot.c
 * and SpecStik adds a Manual screen, a keypad, and the settings and
 * calibration screens the stock menus used to provide.
 *
 * Text is drawn with the DipStick anti-aliased fonts through the stock
 * spi_buffer a few rows at a time, so it needs no extra RAM.
 *
 * Screens are immediate mode: one function per screen both draws it and
 * handles a tap or jog press, so no button table is kept in RAM. They are
 * drawn from ss_poll() and ss_ui_process(), at the top of the sweep thread.
 *
 * Included from ui.c (uses its button and touch helpers).
 * GPL v3 or later, like the rest of the firmware.
 */

// Built for size the way upstream builds its own UI code (see the pragmas in ui.c,
// plot.c and main.c). The build flags themselves are upstream's, unchanged: building
// the RTOS and drivers with -Os stops the Basic from starting (issue #1).
#pragma GCC push_options
#pragma GCC optimize ("Os")

#ifndef SS_NAME
#define SS_NAME "SpecStik"
#endif
#ifndef SS_VERSION
#define SS_VERSION "0.7.0-pre"
#endif

//------------------------------------------------------------------------------
// Layout
//------------------------------------------------------------------------------
#define SW       LCD_WIDTH
#define SH       LCD_HEIGHT
#ifdef TINYSA4
#define S_BAR    30            // title bar
#define S_KEYS   52            // soft key row
#define S_PAD    8
#else
#define S_BAR    20
#define S_KEYS   38
#define S_PAD    5
#endif
#define S_KEYS_Y (SH - S_KEYS)
#define S_TOP    (S_BAR + S_PAD)
#define SS_PAGE_ROWS 4         // rows per page of a paged grid: as many as take a finger

// Colours (stock RGB565 macro: already in LCD byte order)
// Themes: DipStick's DAY and DT colours, a blue one, and a colour-blind safe one after
// DipStick's CB SAFE (blue = good, yellow = check, magenta = bad; no red against green)
enum { K_BG, K_TEXT, K_MUTED, K_LINE, K_ACCENT, K_GOOD, K_WARN, K_BAD, K_KEY, K_TRACE, K_FOCUS, K_N };
static const pixel_t ss_themes[4][K_N] = {
  { RGB565(255,255,255), RGB565(26,26,26),    RGB565(94,94,94),    RGB565(214,210,198), RGB565(20,70,184),  RGB565(11,122,59),
    RGB565(184,80,0),    RGB565(200,40,40),   RGB565(236,232,220), RGB565(130,165,235), RGB565(255,140,0) },
  { RGB565(0,0,0),       RGB565(255,255,255), RGB565(160,160,160), RGB565(60,60,60),    RGB565(255,208,0),  RGB565(46,224,127),
    RGB565(255,158,27),  RGB565(255,50,50),   RGB565(38,38,44),    RGB565(0,200,255),   RGB565(0,160,255) },
  { RGB565(9,20,36),     RGB565(240,246,255), RGB565(140,160,190), RGB565(40,64,100),   RGB565(60,190,255), RGB565(120,240,190),
    RGB565(255,180,80),  RGB565(255,110,110), RGB565(26,46,76),    RGB565(0,140,210),   RGB565(255,255,255) },
  { RGB565(0,0,0),       RGB565(255,255,255), RGB565(140,148,158), RGB565(86,96,108),   RGB565(255,158,27), RGB565(77,163,255),
    RGB565(240,228,66),  RGB565(240,110,200), RGB565(35,42,51),    RGB565(44,92,140),   RGB565(255,255,255) },
};
static const pixel_t *TH = ss_themes[0];
#define C_BG     TH[K_BG]
#define C_TEXT   TH[K_TEXT]
#define C_MUTED  TH[K_MUTED]
#define C_LINE   TH[K_LINE]
#define C_ACCENT TH[K_ACCENT]
#define C_GOOD   TH[K_GOOD]
#define C_WARN   TH[K_WARN]
#define C_BAD    TH[K_BAD]
#define C_KEY    TH[K_KEY]
#define C_TRACE  TH[K_TRACE]
#define C_FOCUS  TH[K_FOCUS]
#define C_WHITE  RGB565(255,255,255)
#define C_BLACK  RGB565(0,0,0)

// Text sizes
enum { T_SMALL = 1, T_BIG = 2, T_HUGE = 3 };

//------------------------------------------------------------------------------
// Screens and state
//------------------------------------------------------------------------------
enum {
  SC_HOME, SC_TX_POWER, SC_TX_ATTEN, SC_TX_BAND, SC_TX_READY, SC_TX_LIVE,
  SC_BANDS, SC_SCAN, SC_REAL, SC_GEN, SC_HUNT_RANGE, SC_HUNT,
  SC_HEALTH, SC_HC_CAL, SC_HC_TEST, SC_HC_RESET, SC_ULTRA, SC_ABOUT, SC_TX_REPEAT,
  SC_SETTINGS, SC_MANUAL, SC_MAN_SETUP, SC_KEYPAD, SC_DFU, SC_HELP,
  SC_CALH, SC_FREQCAL, SC_BUSY                           // SpecStik-only firmware (Basic)
};
// What a band list was opened for
enum { BF_TX, BF_SCAN, BF_REAL, BF_GEN };
// Is It Real? steps and verdicts
enum { RV_NONE, RV_REAL, RV_OVERLOAD, RV_INTERNAL, RV_SPUR, RV_GONE };

enum { P_DRAW, P_HIT, P_DONE };

static struct {
  uint8_t active, dirty, live, newdata, ret_pending;
  uint8_t scr, back, after_ultra, bfor;     // screen, screen Back goes to, screen after Ultra info, band list purpose
  uint8_t pass, bi, bn, focus;              // immediate mode: pass, button index, button count, jog focus
  int16_t hx, hy;                           // tap position (-1: jog press on the focused button, -2: Back)
  uint8_t band, power, atten, phase, iatt, fclose;   // TX Check; band SS_BANDS = custom
  uint8_t gmod, glevel, gstep, gon;         // Generator
  uint8_t hrange, sound, step, verdict;     // RFI Hunt, Is It Real?
  uint8_t reset_arm, small, tile, lastv, hscr;   // hscr: the screen Help was opened from
  uint8_t page;                             // current page of a paged grid on this screen
  uint8_t manfor;                           // Manual setup opened for: 0 the Manual graph, 1 Find noise
  uint8_t minput, matt, mrbw, kt, kn;       // Manual screen and keypad
  int16_t kidx;
  char kb[12];
  freq_t mf0, mf1;
  int16_t mark;                             // marker point index, -1 none
  float fund, h[4], lv[3], peak, maxhold, last;
  freq_t ffund, fmark, gf;
} S;

bool ss_active(void) { return S.active; }

//------------------------------------------------------------------------------
// Bands
//------------------------------------------------------------------------------
typedef struct { const char *name; uint32_t lo, hi; } ss_band_t;   // kHz
static const ss_band_t ss_bands[] = {
  {"160m",   1800,    2000}, {"80m",    3500,    4000}, {"60m",    5330,    5410},
  {"40m",    7000,    7300}, {"30m",   10100,   10150}, {"20m",   14000,   14350},
  {"17m",   18068,   18168}, {"15m",   21000,   21450}, {"12m",   24890,   24990},
  {"10m",   28000,   29700}, {"6m",    50000,   54000}, {"2m",   144000,  148000},
  {"1.25m",222000,  225000}, {"70cm", 420000,  450000}, {"33cm", 902000,  928000},
#ifdef TINYSA4
  {"23cm",1240000, 1300000}, {"13cm",2300000, 2450000},
#endif
};
#define SS_BANDS ((int)(sizeof ss_bands / sizeof ss_bands[0]))
// "Custom" at the end of a band list: one frequency typed on the keypad, +-500 kHz
static char ss_cname[16];
static ss_band_t ss_custom = {ss_cname, 0, 0};
static const ss_band_t *ss_bd(void) { return S.band < SS_BANDS ? &ss_bands[S.band] : &ss_custom; }
#define KHZ(k) ((freq_t)(k) * 1000)

// RFI Hunt ranges
static const ss_band_t ss_ranges[] = {
  {"HF 1-30 MHz", 1000, 30000}, {"VHF 30-300", 30000, 300000},
#ifdef TINYSA4
  {"UHF 300-800", 300000, 800000},
#else
  {"UHF 300-960", 300000, 960000},
#endif
};
#define SS_RANGES 3

// Radio power classes for TX Check: watts and the total attenuation that puts
// the tinySA input near -15 dBm (tinysa.org Transmitters page: -20 to -10 dBm)
static const struct { const char *name; uint8_t atten; } ss_powers[] = {
  {"5 W", 50}, {"10 W", 55}, {"50 W", 60}, {"100 W", 65},
};
#define SS_POWERS 4

// Saved in the config's unused word (no layout change): band+1, atten, power+1, flags
#define SS_CFG ((uint8_t *)&config.dummy)
#define SSF_SOUND 0x01
// Harmonics measured by Check my radio: 2nd..5th on the Ultra, 2nd and 3rd on the Basic
#ifdef TINYSA4
#define SS_HARM 4
#else
#define SS_HARM 2
#endif
#define SS_THEME ((SS_CFG[3] >> 1) & 3)

//------------------------------------------------------------------------------
// Text: DipStick anti-aliased fonts (dt_fonts.c on the Ultra, dt_fonts_basic.c on the Basic)
//------------------------------------------------------------------------------
#include "dt_fonts.h"
static const dt_glyph_t *ss_glyph(const dt_font_t *f, uint8_t ch) {
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}
typedef struct { int8_t top, h; } ss_box_t;
static ss_box_t ss_font_box(const dt_font_t *f) {
  static const dt_font_t *cf[3];
  static ss_box_t cb[3];
  for (int i = 0; i < 3; i++) if (cf[i] == f) return cb[i];
  int top = 127, bot = -127;
  for (int ch = 0x21; ch <= 0x7e && ch <= f->last; ch++) {
    const dt_glyph_t *g = ss_glyph(f, ch);
    if (!g || !g->w) continue;
    if (g->yo < top) top = g->yo;
    if (g->yo + g->h > bot) bot = g->yo + g->h;
  }
  ss_box_t r = {(int8_t)top, (int8_t)(bot - top)};
  for (int i = 0; i < 3; i++) if (!cf[i]) { cf[i] = f; cb[i] = r; break; }
  return r;
}
static const dt_font_t *ss_font(int size, const char *s) {
  if (size == T_SMALL) return &dt_font_body;
  if (size == T_BIG) return &dt_font_big;
  for (const char *p = s; *p; p++) {             // huge has digits, '.', '-' only
    const dt_glyph_t *g = ss_glyph(&dt_font_huge, (uint8_t)*p);
    if (*p != ' ' && (!g || !g->w)) return &dt_font_big;
  }
  return &dt_font_huge;
}
static int ss_font_h(int size) { return ss_font_box(ss_font(size, "0")).h; }
static int ss_width(int size, const char *s) {
  const dt_font_t *f = ss_font(size, s);
  int w = 0;
  for (; *s; s++) { const dt_glyph_t *g = ss_glyph(f, (uint8_t)*s); if (g) w += g->adv; }
  return w;
}
#define SS_SWAP(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))
static int ss_text(int x, int y, int align, int size, pixel_t fg, pixel_t bg, const char *s) {
  const dt_font_t *f = ss_font(size, s);
  ss_box_t bx = ss_font_box(f);
  int w = ss_width(size, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  if (w <= 0) return 0;
  if (x < 0) x = 0;
  if (x + w > SW) w = SW - x;
  static pixel_t ramp[16], r_fg = 1, r_bg = 1;   // 16 shades background..text
  if (fg != r_fg || bg != r_bg) {
    uint16_t F = SS_SWAP(fg), B = SS_SWAP(bg);
    for (int a = 0; a < 16; a++) {
      int r = ((F >> 11) * a + (B >> 11) * (15 - a) + 7) / 15;
      int g = (((F >> 5) & 63) * a + ((B >> 5) & 63) * (15 - a) + 7) / 15;
      int b = ((F & 31) * a + (B & 31) * (15 - a) + 7) / 15;
      ramp[a] = SS_SWAP((uint16_t)(r << 11 | g << 5 | b));
    }
    r_fg = fg; r_bg = bg;
  }
  int rows = SPI_BUFFER_SIZE / w;
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    pixel_t *buf = spi_buffer;
    for (int i = 0; i < w * rh; i++) buf[i] = bg;
    int gx = 0;
    for (const char *p = s; *p; p++) {
      const dt_glyph_t *g = ss_glyph(f, (uint8_t)*p);
      if (!g) continue;
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (g->w && gr0 < gr1) {
        const uint8_t *d = f->bits + g->off;
        int ox = gx + g->xo, oy = g->yo - bx.top - r0, end = gr1 * g->w;
        int col = 0, row = 0;
        pixel_t *line = buf + oy * w + ox;
        for (int pos = 0, i = 0; pos < end; ) {
          int a, n;
          switch (f->rle) {                              // see tools/dtfont.py
          case 1:  { uint8_t v = d[i++]; a = v >> 4; n = (v & 15) + 1; break; }
          case 2:  a = ((d[pos >> 2] >> (6 - 2 * (pos & 3))) & 3) * 5; n = 1; break;
          case 3:  { uint8_t v = d[i++]; a = (v >> 6) * 5; n = (v & 63) + 1; break; }
          default: a = (pos & 1) ? (d[pos >> 1] & 15) : (d[pos >> 1] >> 4); n = 1; break;
          }
          pos += n;
          while (n--) {
            if (a && row >= gr0 && (unsigned)(ox + col) < (unsigned)w && (unsigned)(oy + row) < (unsigned)rh)
              line[col] = ramp[a];
            if (++col == g->w) { col = 0; row++; line += w; }
          }
        }
      }
      gx += g->adv;
    }
    ili9341_bulk(x, y + r0, w, rh);
  }
  return w;
}

static void ss_fill(int x, int y, int w, int h, pixel_t c) {
  if (w <= 0 || h <= 0) return;
  background_color = c; ili9341_fill(x, y, w, h);
}
#define LINE_H(sz) (ss_font_h(sz) + S_PAD)
// Text in a fixed-width field: clears what's left of the field (live values)
static void ss_textf(int x, int y, int align, int size, pixel_t fg, pixel_t bg, int fw, const char *s) {
  int w = ss_text(x, y, align, size, fg, bg, s), h = ss_font_h(size);
  int x0 = align == 1 ? x - fw / 2 : align == 2 ? x - fw : x;
  int tx = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
  if (tx > x0) ss_fill(x0, y, tx - x0, h, bg);
  if (tx + w < x0 + fw) ss_fill(tx + w, y, x0 + fw - tx - w, h, bg);
}

//------------------------------------------------------------------------------
// Number formats
//------------------------------------------------------------------------------
static void ss_fmt_mhz(char *b, int n, freq_t f) {
  if (f >= 100000000) plot_printf(b, n, "%.3f MHz", (float)f / 1e6f);
  else plot_printf(b, n, "%.4f MHz", (float)f / 1e6f);
}
// 10^(dBW/10); expf is already in the firmware, powf would add a lot of flash
static float ss_watts(float dbm) { return expf((dbm - 30.0f) * 0.2302585f); }
static void ss_fmt_watts(char *b, int n, float dbm) {
  float w = ss_watts(dbm);
  if (w >= 10.0f) plot_printf(b, n, "%d", (int)(w + 0.5f));
  else if (w >= 1.0f) plot_printf(b, n, "%.1f", w);
  else plot_printf(b, n, "%d", (int)(w * 1000.0f + 0.5f));
}
static const char *ss_watts_unit(float dbm) { return ss_watts(dbm) >= 1.0f ? "W" : "mW"; }

//------------------------------------------------------------------------------
// Immediate mode widgets
//------------------------------------------------------------------------------
static void ss_go(uint8_t scr) { S.scr = scr; S.focus = 0; S.page = 0; S.dirty = true; S.live = false; S.mark = -1; }

// Filled box with rounded corners
static void ss_rfill(int x, int y, int w, int h, pixel_t c) {
  static const uint8_t rc[4] = {4, 2, 1, 1};
  for (int i = 0; i < 4; i++) {
    ss_fill(x + rc[i], y + i, w - 2 * rc[i], 1, c);
    ss_fill(x + rc[i], y + h - 1 - i, w - 2 * rc[i], 1, c);
  }
  ss_fill(x, y + 4, w, h - 8, c);
}
// Home tile icons, 16x16, drawn at s px per dot
static const uint16_t ss_icons[6][16] = {
  {0x0800,0x0800,0x0800,0x0800,0x3ff0,0x2010,0x2fd0,0x2850,0x2fd0,0x2010,0x2d90,0x2010,0x2d90,0x2010,0x3ff0,0x0000},
  {0x07e0,0x0c30,0x1818,0x0018,0x0030,0x0060,0x00c0,0x0180,0x0180,0x0180,0x0000,0x0180,0x0180,0x0000,0x0000,0x0000},
  {0x0000,0x0020,0x0020,0x0020,0x0820,0x0820,0x0828,0x0a28,0x2a28,0x2aaa,0x2aaa,0x2aaa,0x2aaa,0xffff,0x0000,0x0000},
  {0x0000,0x0000,0x300c,0x4812,0x4812,0x8421,0x8421,0x0420,0x0240,0x0240,0x0180,0x0000,0x0000,0x0000,0x0000,0x0000},
  {0x0fc0,0x1020,0x2010,0x2490,0x2b50,0x2010,0x1020,0x0fc0,0x0060,0x0030,0x0018,0x000c,0x0006,0x0000,0x0000,0x0000},
  {0x0070,0x0088,0x0090,0x0124,0x027c,0x0480,0x0900,0x1200,0x2400,0x4800,0x7000,0x0000,0x0000,0x0000,0x0000,0x0000},
};
static void ss_icon(int x, int y, int id, int s, pixel_t c) {
  for (int r = 0; r < 16; r++)
    for (int k = 0; k < 16; ) {
      if (!(ss_icons[id][r] & (0x8000 >> k))) { k++; continue; }
      int k0 = k;
      while (k < 16 && (ss_icons[id][r] & (0x8000 >> k))) k++;
      ss_fill(x + k0 * s, y + r * s, (k - k0) * s, s, c);
    }
}

// A button: drawn in the draw pass, returns true when tapped or jog-pressed
static bool ss_btn(int x, int y, int w, int h, const char *label, pixel_t bg, pixel_t fg) {
  int i = S.bi++;
  if (S.pass == P_DRAW) {
    if (S.live) return false;
    if (i == S.focus) { ss_rfill(x, y, w, h, C_FOCUS); ss_rfill(x + 2, y + 2, w - 4, h - 4, bg); }
    else ss_rfill(x, y, w, h, bg);
    char l2[24];                                         // "line 1\nline 2", or a list row "Name\tvalue"
    const char *nl = strchr(label, '\n');
    const char *tab = strchr(label, '\t');
    if (tab) nl = tab;
    int n1 = nl ? nl - label : (int)strlen(label), lines = nl ? 2 : 1;
    if (n1 > (int)sizeof l2 - 1) n1 = sizeof l2 - 1;
    memcpy(l2, label, n1); l2[n1] = 0;
    if (S.tile) {                                        // Home tile: icon, name, then a hint (Ultra) or the name's second line (Basic)
#ifdef TINYSA4
      int sc = 3, s2 = T_SMALL; pixel_t c2 = C_MUTED;
#else
      int sc = 2, s2 = T_BIG; pixel_t c2 = fg;
#endif
      int ih = 16 * sc, y0 = y + (h - ih - 2 * S_PAD - ss_font_h(T_BIG) - ss_font_h(s2)) / 2;
      ss_icon(x + w / 2 - ih / 2, y0, S.tile - 1, sc, C_ACCENT);
      ss_text(x + w / 2, y0 + ih + S_PAD, 1, T_BIG, fg, bg, l2);
      if (nl) ss_text(x + w / 2, y0 + ih + 2 * S_PAD + ss_font_h(T_BIG), 1, s2, c2, bg, nl + 1);
      return false;
    }
    if (tab) {                                           // list row: name on the left, its value on the right
      ss_text(x + 2 * S_PAD, y + (h - ss_font_h(T_BIG)) / 2, 0, T_BIG, fg, bg, l2);
      ss_text(x + w - 2 * S_PAD, y + (h - ss_font_h(T_SMALL)) / 2, 2, T_SMALL, C_MUTED, bg, tab + 1);
      return false;
    }
    int size = S.small ? T_SMALL : T_BIG;
    if (size == T_BIG && (ss_width(T_BIG, l2) > w - 6 || (nl && ss_width(T_BIG, nl + 1) > w - 6) || lines * LINE_H(T_BIG) > h)) size = T_SMALL;
    int th = ss_font_h(size), lh = LINE_H(size);
    int ty = y + (h - th - (lines - 1) * lh) / 2;
    ss_text(x + w / 2, ty, 1, size, fg, bg, l2);
    if (nl) ss_text(x + w / 2, ty + lh, 1, size, fg, bg, nl + 1);
    return false;
  }
  if (S.pass != P_HIT) return false;
  bool hit = (S.hx == -1) ? (i == S.focus) : (S.hx >= x && S.hx < x + w && S.hy >= y && S.hy < y + h);
  if (hit) { S.pass = P_DONE; S.dirty = true; S.live = false; }
  return hit;
}
static bool ss_key(int k, const char *label) {           // bottom soft key 0..3
  if (!label) { S.bi++; return false; }
  int w = SW / 4;
#ifndef TINYSA4
  S.small = 1;                                           // Basic: one font for the whole key row
#endif
  bool r = ss_btn(k * w + 2, S_KEYS_Y + 3, w - 4, S_KEYS - 5, label, k == 3 ? C_ACCENT : C_KEY, k == 3 ? C_BG : C_TEXT);
  S.small = 0;
  return r;
}
static bool ss_back_at(int k) {                         // also answers a long press on the jog switch
  bool r = ss_key(k, "Back");
  if (S.pass == P_HIT && S.hx == -2) { S.pass = P_DONE; S.dirty = true; S.live = false; return true; }
  return r;
}
static bool ss_back(void) { return ss_back_at(0); }

static void ss_title(const char *t, const char *right) {
  if (S.pass != P_DRAW || S.live) return;
#ifdef TINYSA4
  int size = T_BIG;
#else
  int size = T_SMALL;
#endif
  ss_fill(0, 0, SW, S_BAR - 2, C_BG);
  ss_fill(0, S_BAR - 2, SW, 2, C_ACCENT);
  ss_text(S_PAD, (S_BAR - 2 - ss_font_h(size)) / 2, 0, size, C_TEXT, C_BG, t);
  int x = SW - S_PAD, ty = (S_BAR - 2 - ss_font_h(T_SMALL)) / 2;
  int v = adc_vbat_read();                               // battery: a rough percentage from its voltage
  if (v > 0) {
    char b[8];
    int pc = (v - 3300) / 9, by = (S_BAR - 2 - 9) / 2;
    if (pc < 0) pc = 0;
    if (pc > 100) pc = 100;
    pixel_t c = pc < 15 ? C_BAD : C_MUTED;
    x -= 20;
    ss_fill(x, by, 18, 9, c); ss_fill(x + 18, by + 3, 2, 3, c);
    ss_fill(x + 1, by + 1, 16, 7, C_BG);
    ss_fill(x + 2, by + 2, pc * 14 / 100, 5, c);
    int n = plot_printf(b, sizeof b - 1, "%d", pc);
    b[n] = '%'; b[n + 1] = 0;
    x -= ss_text(x - 4, ty, 2, T_SMALL, C_MUTED, C_BG, b) + 12;
  }
  // Level calibration: always said when it is missing; "Cal OK" when there is room for it
  if (!config.input_is_calibrated) x -= ss_text(x, ty, 2, T_SMALL, C_BAD, C_BG, "No cal") + 8;
  else if (SW > 400 || !right) x -= ss_text(x, ty, 2, T_SMALL, C_GOOD, C_BG, "Cal OK") + 8;
  if (S.scr != SC_HELP) x -= ss_text(x, ty, 2, T_SMALL, C_BG, C_ACCENT, " ? ") + 8;   // tap the top bar: Help
  if (right) ss_text(x, ty, 2, T_SMALL, C_MUTED, C_BG, right);
}
// A line of static text (draw pass only, not on live redraws)
static void ss_line(int x, int y, int align, int size, pixel_t c, const char *s) {
  if (S.pass == P_DRAW && !S.live) ss_text(x, y, align, size, c, C_BG, s);
}
// Static text: '\n' starts a new line, long lines wrap at spaces. Returns y below it.
static int ss_para(int y, int size, pixel_t c, const char *s) {
  static char b[96];                                     // static: keeps 96 bytes off the sweep thread's stack
  while (*s) {
    int n = 0, cut = 0;
    while (*s && *s != '\n') {
      b[n] = *s; b[n + 1] = 0;
      if ((ss_width(size, b) > SW - 2 * S_PAD || n >= (int)sizeof b - 2) && cut) { s -= n - cut; n = cut; break; }
      if (n >= (int)sizeof b - 2) break;
      if (*s == ' ') cut = n;
      n++; s++;
    }
    b[n] = 0;
    while (*s == ' ' || *s == '\n') { if (*s++ == '\n') break; }
    ss_line(S_PAD, y, 0, size, c, b);
    y += LINE_H(size);
  }
  return y;
}

// A grid of buttons in reading order. Returns the index tapped, or -1.
//
// maxrows > 0 splits a grid taller than that into pages, with Prev and Next on
// soft keys 1 and 2, so a long list keeps its buttons at a size a finger can
// hit instead of shrinking them. A screen asking for this leaves keys 1 and 2
// free. maxrows 0 is the old behaviour: everything on one screen, however small.
static int ss_grid_rows(int n, int cols, int y0, int y1, const char *(*label)(int), int sel, int maxrows) {
  int first = 0, pages = 1, rows = (n + cols - 1) / cols;
  if (maxrows > 0 && rows > maxrows) {
    int per = maxrows * cols;
    pages = (n + per - 1) / per;
    if (S.page >= pages) S.page = (uint8_t)(pages - 1);
    first = S.page * per;
    n -= first;
    if (n > per) n = per;
    rows = maxrows;                                      // same button size on every page
  }
  int gw = (SW - S_PAD) / cols, gh = (y1 - y0) / rows;
  for (int i = 0; i < n; i++) {
    int x = S_PAD + (i % cols) * gw, y = y0 + (i / cols) * gh, g = first + i;
    if (ss_btn(x, y, gw - S_PAD, gh - S_PAD, label(g), g == sel ? C_ACCENT : C_KEY, g == sel ? C_BG : C_TEXT)) return g;
  }
  if (pages > 1) {                                       // keys 1 and 2 page, declared on every page
    bool prev = ss_key(1, S.page ? "< Prev" : NULL);
    bool next = ss_key(2, S.page < pages - 1 ? "Next >" : NULL);
    if (prev || next) {
      S.page = (uint8_t)(S.page + (next ? 1 : -1));
      S.focus = 0;                                       // the old focus can be off this page
      S.dirty = true;                                    // a shorter page would leave the last one behind
    }
  }
  return -1;
}
static int ss_grid(int n, int cols, int y0, int y1, const char *(*label)(int), int sel) {
  return ss_grid_rows(n, cols, y0, y1, label, sel, 0);
}

//------------------------------------------------------------------------------
// Analyzer set-up
//------------------------------------------------------------------------------
static bool ss_need_high(freq_t f) {                     // Basic: above the LOW input range
#ifdef TINYSA4
  (void)f; return false;
#else
  return f > DEFAULT_MAX_FREQ;
#endif
}
static bool ss_need_ultra(freq_t f) {
#ifdef TINYSA4
  return f > NORMAL_MAX_FREQ && !config.ultra;
#else
  (void)f; return false;
#endif
}
// Fresh input mode, no external gain, dBm
static void ss_sa(freq_t f0, freq_t f1, bool lna) {
  int m = ss_need_high(f1) ? M_HIGH : M_LOW;
  reset_settings(m);
  set_unit(U_DBM);
  set_external_gain(0);
#ifdef TINYSA4
  set_extra_lna(lna);
#else
  (void)lna;
#endif
  set_sweep_frequency(ST_START, f0);
  set_sweep_frequency(ST_STOP, f1);
  sweep_mode = SWEEP_ENABLE;
}
static void ss_window(freq_t c, freq_t span) {
  set_sweep_frequency(ST_CENTER, c);
  set_sweep_frequency(ST_SPAN, span);
}
// Peak of the actual trace: index, or -1. Skips the Basic's own 48 MHz clock harmonics if asked.
static int ss_peak(bool skip_clock) {
  int best = -1;
  float v = -200.0f;
  for (int i = 0; i < sweep_points; i++) {
    if (skip_clock) {
#ifndef TINYSA4
      freq_t f = getFrequency(i), r = f % 48000000;
      if (f > 1000000 && (r < 50000 || r > 48000000 - 50000)) continue;
#endif
    }
    if (actual_t[i] > v) { v = actual_t[i]; best = i; }
  }
  return best;
}
static float ss_max_near(freq_t f, freq_t w) {           // highest level within f +- w
  float v = -200.0f;
  for (int i = 0; i < sweep_points; i++) {
    freq_t g = getFrequency(i);
    if (g + w >= f && g <= f + w && actual_t[i] > v) v = actual_t[i];
  }
  return v;
}

//------------------------------------------------------------------------------
// Spectrum plot, drawn in vertical strips through spi_buffer (with grid, no flicker)
//------------------------------------------------------------------------------
static void ss_plot(int px, int py, int pw, int ph, float top) {
  int cols = SPI_BUFFER_SIZE / ph;
  if (cols > 32) cols = 32;
  int16_t yv[32];
  int n = sweep_points, mcol = -1;
  if (S.mark >= 0 && n > 1) mcol = S.mark * (pw - 1) / (n - 1);
  for (int x0 = 0; x0 < pw; x0 += cols) {
    int c = pw - x0 < cols ? pw - x0 : cols;
    for (int k = 0; k < c; k++) {                        // highest point under each column
      int x = x0 + k;
      int i0 = x * (n - 1) / pw, i1 = (x + 1) * (n - 1) / pw;
      float v = -200.0f;
      for (int i = i0; i <= i1 && i < n; i++) if (actual_t[i] > v) v = actual_t[i];
      int y = (int)((top - v) * ph / 80.0f);             // 80 dB tall, 10 dB per division
      yv[k] = y < 0 ? 0 : y > ph ? ph : y;
    }
    pixel_t *b = spi_buffer;
    for (int r = 0; r < ph; r++) {
      bool grid = (r % (ph / 8)) == 0;
      for (int k = 0; k < c; k++) {
        int x = x0 + k;
        pixel_t p = C_BG;
        if (grid || (x % (pw / 10)) == 0) p = C_LINE;
        if (r >= yv[k]) p = r == yv[k] ? C_TEXT : C_TRACE;
        if (x == mcol) p = C_ACCENT;
        *b++ = p;
      }
    }
    ili9341_bulk(px + x0, py, c, ph);
  }
}
static float ss_plot_top(float peak) {
  int t = ((int)(peak + 15.0f) / 10) * 10;
  if (peak + 15.0f < 0) t -= 10;
  if (t > 20) t = 20;
  if (t < -60) t = -60;
  return (float)t;
}

//------------------------------------------------------------------------------
// Shared screen parts
//------------------------------------------------------------------------------
static int ss_band_count(void);
static const char *ss_band_label(int i) { return i < ss_band_count() - 1 ? ss_bands[i].name : "Custom"; }
static const char *ss_power_label(int i) { return ss_powers[i].name; }
static const char *ss_range_label(int i) { return i < SS_RANGES ? ss_ranges[i].name : "Custom range"; }

static void ss_open_band_list(uint8_t purpose, uint8_t back) { S.bfor = purpose; S.back = back; ss_go(SC_BANDS); }

#ifndef SS_ONLY
// Leave to the stock tinySA screens
static void ss_expert(void) {
  S.active = false;
#ifdef TINYSA4
  pwm_stop();
#endif
  reset_settings(M_LOW);
  set_external_gain(0);
  sweep_mode = SWEEP_ENABLE;
  ili9341_set_background(LCD_BG_COLOR);
  ili9341_clear_screen();
  ui_mode_normal();
  redraw_request |= REDRAW_AREA | REDRAW_FREQUENCY | REDRAW_CAL_STATUS | REDRAW_BATTERY;
}
#endif
static void ss_save(void) { config_save(); }

//------------------------------------------------------------------------------
// HOME
//------------------------------------------------------------------------------
#ifdef TINYSA4
static const char *const ss_home_items[6] = {"Check my radio\nWatts + harmonics", "Is it real?\nSpot fake signals", "Scan a band\nSee what's on air",
                                             "Test a receiver\nSignal generator", "Find noise\nHunt down RFI", "Settings\nTheme, calibrate"};
#else
static const char *const ss_home_items[6] = {"Check my\nradio", "Is it\nreal?", "Scan a\nband", "Test a\nreceiver", "Find\nnoise", "Settings"};
#endif
static void ss_man_start(void);
static void ss_man_range(void);
static void ss_keypad(uint8_t target);
enum { KT_START, KT_STOP, KT_LEVEL, KT_10MHZ, KT_FREQ };
static void scr_home(void) {
  ss_title(SS_NAME, SS_VERSION);
  int i = -1, gw = (SW - S_PAD) / 3, gh = (S_KEYS_Y - S_TOP) / 2;
  for (int k = 0; k < 6; k++) {
    S.tile = k + 1;
    if (ss_btn(S_PAD + (k % 3) * gw, S_TOP + (k / 3) * gh, gw - S_PAD, gh - S_PAD, ss_home_items[k], C_KEY, C_TEXT)) i = k;
  }
  S.tile = 0;
#ifdef SS_ONLY
  if (ss_key(0, "Manual")) { ss_man_start(); return; }   // set everything by hand
#else
  if (ss_key(0, "Expert")) { ss_expert(); return; }
#endif
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "About")) ss_go(SC_ABOUT);
  switch (i) {
  case 0: ss_go(SS_CFG[0] && SS_CFG[1] && SS_CFG[2] ? SC_TX_REPEAT : SC_TX_POWER); break;
  case 1: ss_open_band_list(BF_REAL, SC_HOME); break;
  case 2: ss_open_band_list(BF_SCAN, SC_HOME); break;
  case 3: ss_open_band_list(BF_GEN, SC_HOME); break;
  case 4: ss_go(SC_HUNT_RANGE); break;
  case 5: ss_go(SC_SETTINGS); break;
  }
}

//------------------------------------------------------------------------------
// BAND LIST (TX Check, Band Scan, Is It Real?, Generator)
//------------------------------------------------------------------------------
static int ss_band_count(void) {
  if (S.bfor == BF_GEN) {                                // generator: low output only
    int n = 0;
#ifdef TINYSA4
    while (n < SS_BANDS && KHZ(ss_bands[n].hi) <= MAX_LOW_OUTPUT_FREQ) n++;
#else
    while (n < SS_BANDS && KHZ(ss_bands[n].hi) <= DEFAULT_MAX_FREQ) n++;
#endif
    return n + 1;
  }
  return SS_BANDS + 1;                                   // one more: Custom
}
static void ss_band_chosen(int b);
static void scr_bands(void) {
  static const char *const t[] = {"Check my radio: band", "Scan a band", "Is it real?: band", "Test a receiver: band"};
  ss_title(t[S.bfor], NULL);
  int n = ss_band_count();
  int i = ss_grid_rows(n, SW > 400 ? 6 : 4, S_TOP, S_KEYS_Y, ss_band_label, (int)SS_CFG[0] - 1, SS_PAGE_ROWS);
  if (ss_back()) { ss_go(S.back); return; }
  if (i == n - 1) {                                      // Custom: a range (Scan a band) or one frequency
    if (S.bfor == BF_SCAN) ss_man_start(); else ss_keypad(KT_FREQ);
  } else if (i >= 0) ss_band_chosen(i);
}

static void ss_scan_start(void);
static void ss_gen_start(void);
static void ss_band_chosen(int b) {
  S.band = b;
  if (b < SS_BANDS) SS_CFG[0] = b + 1;                   // a custom frequency is not remembered
  if (ss_need_ultra(KHZ(ss_bd()->hi))) { S.after_ultra = S.bfor; ss_go(SC_ULTRA); return; }
  switch (S.bfor) {
  case BF_TX:   ss_save(); ss_go(SC_TX_READY); break;
  case BF_SCAN: case BF_REAL: ss_scan_start(); break;
  case BF_GEN:  ss_gen_start(); break;
  }
}

//------------------------------------------------------------------------------
// ULTRA MODE INFO (Ultra only: bands above the normal range)
//------------------------------------------------------------------------------
#ifdef TINYSA4
static void scr_ultra(void) {
  ss_title("Ultra mode", NULL);
  int y = ss_para(S_TOP, T_BIG, C_ACCENT, S.after_ultra == 0xFF ? "Turn on Ultra mode?" : "This band needs Ultra mode.");
  ss_para(y, T_SMALL, C_TEXT, "Above the normal range the tinySA uses harmonic mixing.\nLevels are less exact and ghost signals can show up.\nDetails: tinysa.org/ultra");
  if (ss_back()) {
    if (S.after_ultra == 0xFF) ss_go(SC_SETTINGS); else ss_open_band_list(S.after_ultra, SC_HOME);
    return;
  }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Turn on")) {
#ifdef TINYSA4
    config.ultra = 1;
    config_save();
    update_min_max_freq();
#endif
    if (S.after_ultra == 0xFF) { ss_go(SC_SETTINGS); return; }
    S.bfor = S.after_ultra;
    ss_band_chosen(S.band);
  }
}
#endif

//------------------------------------------------------------------------------
// TX CHECK: power class -> attenuators -> band -> ready -> live
//------------------------------------------------------------------------------
static void scr_tx_power(void) {
  ss_title("Check my radio 1/3: power", NULL);
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "How much power does the radio put out?");
  y = ss_para(y, T_SMALL, C_MUTED, "Pick the next size up. Use FM or CW: a steady carrier.");
  int i = ss_grid(SS_POWERS, 4, y + S_PAD, S_KEYS_Y - S_PAD, ss_power_label, (int)SS_CFG[2] - 1);
  if (ss_back()) { ss_go(SC_HOME); return; }
  if (i >= 0) {
    S.power = i; SS_CFG[2] = i + 1;
    if (SS_CFG[1] == 0) SS_CFG[1] = ss_powers[i].atten / 10 * 10;
    S.atten = SS_CFG[1];
    ss_go(SC_TX_ATTEN);
  }
}

static void scr_tx_atten(void) {
  char b[40];
  ss_title("Check my radio 2/3: pads", NULL);
  int y = S_TOP, lh = LINE_H(T_SMALL);
  int need = ss_powers[S.power].atten;
  plot_printf(b, sizeof b, "For %s use about %d dB in total:", ss_powers[S.power].name, need);
  ss_line(S_PAD, y, 0, T_SMALL, C_TEXT, b); y += lh;
  y = ss_para(y, T_SMALL, C_TEXT, "a 30 dB pad on the tinySA, then power pads\nrated for the full TX power in front of it.");
  y = ss_para(y, T_SMALL, C_WARN, "Never connect a radio straight to the tinySA!") + S_PAD;
  y = ss_para(y, T_BIG, C_ACCENT, "Total attenuation fitted:");
  int bh = ss_font_h(T_HUGE) + 2 * S_PAD, bw = SW / 7;
  if (ss_btn(S_PAD, y, bw, bh, "-10", C_KEY, C_TEXT) && S.atten >= 10) S.atten -= 10;
  if (ss_btn(S_PAD * 2 + bw, y, bw, bh, "-1", C_KEY, C_TEXT) && S.atten >= 1) S.atten -= 1;
  if (ss_btn(SW - S_PAD * 2 - bw * 2, y, bw, bh, "+1", C_KEY, C_TEXT) && S.atten < 99) S.atten += 1;
  if (ss_btn(SW - S_PAD - bw, y, bw, bh, "+10", C_KEY, C_TEXT) && S.atten <= 89) S.atten += 10;
  if (S.pass == P_DRAW) {
    plot_printf(b, sizeof b, "%d dB", S.atten);
    ss_textf(SW / 2, y + S_PAD, 1, T_BIG, S.atten + 5 < need ? C_BAD : C_TEXT, C_BG, SW / 3, b);
    ss_textf(SW / 2, y + S_PAD + LINE_H(T_BIG), 1, T_SMALL, C_BAD, C_BG, SW / 3, S.atten + 5 < need ? "Too little!" : "");
  }
  if (ss_back()) { ss_go(SC_TX_POWER); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Next")) { SS_CFG[1] = S.atten; ss_open_band_list(BF_TX, SC_TX_ATTEN); }
}

static void scr_tx_ready(void) {
  char b[40];
  ss_title("Check my radio 3/3: ready?", ss_bd()->name);
  int y = S_TOP, lh = LINE_H(T_BIG); (void)lh;
#ifdef TINYSA4
  plot_printf(b, sizeof b, "1. Radio, %d dB pads, tinySA.", S.atten);
#else
  // Arrow at the left edge, pointing at the jack: HIGH is the upper one, LOW the lower
  bool high = ss_need_high(KHZ(ss_bd()->hi));
  if (S.pass == P_DRAW && !S.live) {
    int ay = high ? S_TOP + 10 : S_KEYS_Y + S_KEYS / 2;
    for (int i = 0; i < 16; i++) ss_fill(i, ay - i / 2, 1, i + 1, C_ACCENT);
    ss_fill(16, ay - 3, 14, 7, C_ACCENT);
    ss_text(34, ay - ss_font_h(T_BIG) / 2, 0, T_BIG, C_ACCENT, C_BG, high ? "HIGH" : "LOW");
  }
  if (high) y += 24;
  plot_printf(b, sizeof b, "1. Radio, %d dB, %s jack.", S.atten, high ? "HIGH" : "LOW");
#endif
  y = ss_para(y, T_BIG, C_TEXT, b);
  y = ss_para(y, T_BIG, C_TEXT, "2. Tap Start.\n3. Key the radio (FM or CW).");
  ss_para(y, T_SMALL, C_MUTED, "A red screen means: stop and add attenuation.");
#ifdef TINYSA4
  if (ss_back()) { ss_open_band_list(BF_TX, SC_TX_ATTEN); return; }
  ss_key(1, NULL);
#else
  ss_key(0, NULL);                                       // the LOW arrow sits here
  if (ss_back_at(1)) { ss_open_band_list(BF_TX, SC_TX_ATTEN); return; }
#endif
  ss_key(2, NULL);
  if (ss_key(3, "Start")) {
    ss_sa(KHZ(ss_bd()->lo) - KHZ(ss_bd()->hi - ss_bd()->lo) / 10,
          KHZ(ss_bd()->hi) + KHZ(ss_bd()->hi - ss_bd()->lo) / 10, false);
    set_external_gain(-(float)S.atten);
    S.iatt = 0;
    if (!ss_need_high(KHZ(ss_bd()->hi))) set_attenuation(0);
    S.phase = 0; S.fclose = 0; S.fund = -200.0f; for (int k = 0; k < SS_HARM; k++) S.h[k] = -200.0f;
    S.ffund = 0;
    ss_go(SC_TX_LIVE);
  }
}

// Asked from Home when a setup is remembered: same again, or the three questions
static void scr_tx_repeat(void) {
  char b[48];
  ss_title("Check my radio", NULL);
  S.band = SS_CFG[0] - 1; S.atten = SS_CFG[1]; S.power = SS_CFG[2] - 1;
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "Same setup as last time?");
  plot_printf(b, sizeof b, "%s radio, %d dB of pads, %s", ss_powers[S.power].name, S.atten, ss_bd()->name);
  ss_para(y + S_PAD, T_BIG, C_ACCENT, b);
  if (ss_back()) { ss_go(SC_HOME); return; }
  ss_key(1, NULL);
  if (ss_key(2, "Change")) { ss_go(SC_TX_POWER); return; }
  if (ss_key(3, "Same")) ss_go(ss_need_ultra(KHZ(ss_bd()->hi)) ? SC_TX_POWER : SC_TX_READY);
}

// US FCC 97.307 limits for the harmonic of a transmitter on f: how many dB better than
// the limit (negative: worse), or 999 when there is no fixed limit (above 225 MHz)
static float ss_min(float a, float b) { return a < b ? a : b; }
static float ss_max(float a, float b) { return a > b ? a : b; }
static float ss_harm_margin(freq_t f, float fund, float harm) {
  float dbc = fund - harm;
  if (f < 30000000) return dbc - 43.0f;
  if (f <= 225000000) {
    if (ss_watts(fund) <= 25.0f)                         // 25 W or less: 40 dB and 25 uW, or 10 uW
      return ss_max(ss_min(dbc - 40.0f, -16.0f - harm), -20.0f - harm);
    return dbc - 60.0f;
  }
  return 999.0f;
}
enum { HV_NONE, HV_PASS, HV_CHECK, HV_FAIL };
static int ss_harm_verdict(freq_t f, float fund, float harm) {
  if (S.band >= SS_BANDS) return HV_NONE;                // custom frequency: amateur limits may not apply
  float m = ss_harm_margin(f, fund, harm);
  return m > 900.0f ? HV_NONE : m >= 0.0f ? HV_PASS : m >= -3.0f ? HV_CHECK : HV_FAIL;
}
static bool ss_harm_measurable(freq_t f) {
#ifdef TINYSA4
  return f <= maxFreq;
#else
  return f <= DEFAULT_MAX_FREQ && !ss_need_high(KHZ(ss_bd()->hi));
#endif
}

static void ss_tx_band(void) {                           // back to the whole band
  freq_t lo = KHZ(ss_bd()->lo), hi = KHZ(ss_bd()->hi), m = (hi - lo) / 10;
  set_sweep_frequency(ST_START, lo - m); set_sweep_frequency(ST_STOP, hi + m);
}
static void ss_tx_data(void) {                           // a sweep has finished
  if (S.phase == 0 && !S.fclose) {                       // the band: find the carrier
    int p = ss_peak(false);
    if (p < 0) return;
    S.fund = actual_t[p]; S.ffund = getFrequency(p);
    float in = S.fund - S.atten;                         // level at the tinySA connector
    if (!ss_need_high(KHZ(ss_bd()->hi))) {               // keep the mixer near -25 dBm
      int want = (int)(in + 25.0f);
      want = want < 0 ? 0 : want > 30 ? 30 : (want + 4) / 5 * 5;
      if (want != S.iatt) { S.iatt = want; set_attenuation(want); return; }
    }
    if (in < -60.0f || in > 0.0f) return;                // nothing keyed, or too strong: stay here
    S.fclose = 1;                                        // the power from a close-up of the carrier, where
    ss_window(S.ffund, 400000);                          // a sweep point lands on its peak
    return;
  }
  if (S.phase == 0) {
    S.fclose = 0;
    float v = ss_max_near(S.ffund, 50000);
    if (v - S.atten < -60.0f) { ss_tx_band(); return; }  // unkeyed meanwhile: look for it again
    S.fund = v;
    S.phase = 1;
  } else {
    S.h[S.phase - 1] = ss_max_near((freq_t)(S.phase + 1) * S.ffund, 50000);
    S.phase = S.phase < SS_HARM ? S.phase + 1 : 0;
  }
  // next window: a harmonic that can be measured, else back to the band
  while (S.phase) {
    freq_t f = (freq_t)(S.phase + 1) * S.ffund;
    if (ss_harm_measurable(f)) { ss_window(f, 400000); return; }
#ifdef TINYSA4
    S.h[S.phase - 1] = (!config.ultra && f <= (freq_t)ULTRA_MAX_FREQ) ? -310.0f : -300.0f;   // -310: needs Ultra mode
#else
    S.h[S.phase - 1] = -300.0f;
#endif
    S.phase = S.phase < SS_HARM ? S.phase + 1 : 0;
  }
  ss_tx_band();
}

static void scr_tx_live(void) {
  char b[40];
  ss_title("Check my radio", ss_bd()->name);
  if (ss_back()) { set_external_gain(0); ss_go(SC_TX_READY); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Home")) { set_external_gain(0); ss_go(SC_HOME); return; }
  if (S.pass != P_DRAW) return;
  int y = S_TOP, cw = SW - 2 * S_PAD, hh = ss_font_h(T_HUGE);
  float in = S.fund - S.atten;
  if (S.fund > -150.0f && in > 0.0f) {                   // danger: over the input limit
    ss_fill(0, S_BAR, SW, S_KEYS_Y - S_BAR, C_BAD);
    ss_text(SW / 2, y + hh / 2, 1, T_BIG, C_WHITE, C_BAD, "STOP TRANSMITTING");
    ss_text(SW / 2, y + hh / 2 + LINE_H(T_BIG), 1, T_BIG, C_WHITE, C_BAD, "Add more attenuation!");
    S.live = false;                                      // next frame clears the red
    return;
  }
  bool keyed = !(S.fund < -150.0f || in < -60.0f);
  if (!S.live || (S.lastv == 0xFE) == keyed) {             // first frame, or keyed <-> not keyed
    ss_fill(0, S_BAR, SW, S_KEYS_Y - S_BAR, C_BG);
    S.lastv = keyed ? 0xFF : 0xFE;
  }
  if (!keyed) {
    ss_textf(SW / 2, y + hh / 3, 1, T_BIG, C_ACCENT, C_BG, cw, "Key the radio now...");
    ss_textf(SW / 2, y + hh / 3 + LINE_H(T_BIG), 1, T_SMALL, C_MUTED, C_BG, cw, "No signal seen on this band yet.");
    S.live = true;
    return;
  }
  // Verdict banner goes here, once the harmonics are known (below)
  int by = y, bh = LINE_H(T_BIG) + S_PAD;
  y += bh + S_PAD;
  // Watts
  ss_fmt_watts(b, sizeof b, S.fund);
  int w = ss_text(SW / 2 - S_PAD, y, 2, T_HUGE, C_TEXT, C_BG, b);
  ss_fill(S_PAD, y, SW / 2 - 2 * S_PAD - w, hh, C_BG);
  ss_textf(SW / 2 + S_PAD, y + hh - ss_font_h(T_BIG), 0, T_BIG, C_TEXT, C_BG, SW / 4, ss_watts_unit(S.fund));
  plot_printf(b, sizeof b, "%.1f dBm", S.fund);
  ss_textf(SW - S_PAD, y, 2, T_SMALL, C_TEXT, C_BG, SW / 5, b);
  ss_fmt_mhz(b, sizeof b, S.ffund);
  ss_textf(SW - S_PAD, y + LINE_H(T_SMALL), 2, T_SMALL, C_TEXT, C_BG, SW / 5, b);
  y += hh + S_PAD;
  // Input level health
  if (in > -10.0f) ss_textf(S_PAD, y, 0, T_SMALL, C_WARN, C_BG, cw, "Strong at the input: add 10 dB for clean harmonics.");
  else ss_textf(S_PAD, y, 0, T_SMALL, C_MUTED, C_BG, cw, "Input level OK. Keep the radio keyed.");
  y += LINE_H(T_SMALL);
  // Harmonics
  int worst = HV_NONE, pend = 0, cant = 0, ultra = 0;
  static const char *const hn[] = {"2nd", "3rd", "4th", "5th"};
#ifdef TINYSA4
#define HFMT(t) "%s: " t                                 // two columns: 2nd, 3rd | 4th, 5th
#else
#define HFMT(t) "%s harmonic: " t
#endif
  for (int k = 0; k < SS_HARM; k++) {
    const char *v = ""; pixel_t c = C_MUTED;
    if (S.h[k] < -305.0f) { plot_printf(b, sizeof b, HFMT("needs Ultra"), hn[k]); cant = 1; ultra = 1; }
    else if (S.h[k] < -250.0f) { plot_printf(b, sizeof b, HFMT("out of range"), hn[k]); cant = 1; }
    else if (S.h[k] < -150.0f) { plot_printf(b, sizeof b, HFMT("measuring..."), hn[k]); pend = 1; }
    else {
      static const char *const vn[] = {"", "PASS", "CHECK", "FAIL"};
      static const uint8_t vc[] = {K_TEXT, K_GOOD, K_WARN, K_BAD};
      int hv = ss_harm_verdict(S.ffund, S.fund, S.h[k]);
      if (hv > worst) worst = hv;
      plot_printf(b, sizeof b, HFMT("%d dBc"), hn[k], -(int)(S.fund - S.h[k] + 0.5f));
      v = vn[hv]; c = TH[vc[hv]];
    }
#ifdef TINYSA4
    int x0 = S_PAD + (k / 2) * (SW / 2), hy = y + (k % 2) * LINE_H(T_BIG), colw = SW / 2 - 2 * S_PAD;
    ss_textf(x0, hy, 0, T_BIG, c, C_BG, *v ? colw * 7 / 10 : colw, b);   // no verdict: the note gets the whole column
    if (*v) ss_textf(x0 + colw, hy, 2, T_BIG, c, C_BG, colw * 3 / 10, v);
#else
    ss_textf(S_PAD, y, 0, T_BIG, c, C_BG, SW * 3 / 4, b);
    ss_textf(SW - S_PAD, y, 2, T_BIG, c, C_BG, SW / 4 - S_PAD, v);
    y += LINE_H(T_BIG);
#endif
  }
#ifdef TINYSA4
  y += 2 * LINE_H(T_BIG);
#endif
  // One plain answer first; redrawn only when it changes
  int state = pend ? 9 : worst * 2 + cant;
  if (state != S.lastv) {
    static const char *const bt[] = {"POWER MEASURED", "YOUR RADIO LOOKS CLEAN", "CLOSE TO THE LIMIT", "HARMONICS TOO STRONG"};
    static const uint8_t bc[] = {K_KEY, K_GOOD, K_WARN, K_BAD};
    const char *t = pend ? "Measuring harmonics..." : (worst == HV_PASS && cant) ? "CLEAN, AS FAR AS I CAN SEE" : bt[worst];
    pixel_t bg = TH[bc[pend ? 0 : worst]], fg = (pend || worst == HV_NONE) ? C_TEXT : worst == HV_FAIL ? C_WHITE : C_BG;
    ss_rfill(S_PAD, by, cw, bh, bg);
    ss_text(SW / 2, by + (bh - ss_font_h(T_BIG)) / 2, 1, T_BIG, fg, bg, t);
    S.lastv = state;
  }
  if (worst >= HV_CHECK && !pend)                        // what to do next, on a marked line
    ss_textf(S_PAD, y, 0, T_SMALL, C_TEXT, C_KEY, cw, worst == HV_FAIL ? " Next: add 10 dB, check again. Still FAIL? Fit a filter." :
                                                                           " Next: add 10 dB of attenuation and check again.");
  else
    ss_textf(S_PAD, y, 0, T_SMALL, C_MUTED, C_BG, cw, ultra ? "Turn on Ultra mode in Settings to measure all harmonics." :
             S.band >= SS_BANDS ? "Custom frequency: no pass / fail limit applied." :
             S.ffund >= 225000000 ? "No fixed US limit above 225 MHz." : "US FCC 97.307 limits. Check local rules.");
  S.live = true;
}

//------------------------------------------------------------------------------
// BAND SCAN and IS IT REAL?
//------------------------------------------------------------------------------
static int ss_px, ss_py, ss_pw, ss_ph;
// The graph of Scan a band and Manual, with room for a dBm scale on the left and
// frequencies underneath
#define SS_SCALE_W (ss_width(T_SMALL, "-100") + 4)
static void ss_plot_area(void) {
  ss_px = S_PAD + SS_SCALE_W; ss_py = S_TOP + LINE_H(T_BIG);
  ss_pw = SW - S_PAD - ss_px; ss_pw -= ss_pw % 10;
  ss_ph = S_KEYS_Y - ss_py - ss_font_h(T_SMALL) - 4; ss_ph -= ss_ph % 8;
}
static void ss_plot_scales(float top) {
  char b[16];
  int fh = ss_font_h(T_SMALL);
  for (int d = 0; d <= 8; d += 2) {                      // a dBm label every 20 dB
    int y = ss_py + d * ss_ph / 8 - fh / 2;
    if (y < ss_py) y = ss_py;
    if (y > ss_py + ss_ph - fh) y = ss_py + ss_ph - fh;
    plot_printf(b, sizeof b, "%d", (int)top - d * 10);
    ss_textf(ss_px - 4, y, 2, T_SMALL, C_MUTED, C_BG, SS_SCALE_W - 2, b);
  }
  for (int k = 0; k < 3; k++) {                          // start, middle and stop in MHz
    uint32_t khz = (uint32_t)(getFrequency(k * (sweep_points - 1) / 2) / 1000);
    plot_printf(b, sizeof b, k == 2 ? "%d.%03d MHz" : "%d.%03d", (int)(khz / 1000), (int)(khz % 1000));
    ss_textf(k == 0 ? ss_px : k == 1 ? ss_px + ss_pw / 2 : ss_px + ss_pw, ss_py + ss_ph + 2, k, T_SMALL, C_MUTED, C_BG, ss_pw / 3 - 4, b);
  }
}

// Readout of the marker (or the peak) and the spectrum: Scan a band and Manual
static void ss_scan_body(void) {
  char b[40];
  int p = ss_peak(true);
  if (p >= 0 && S.newdata) S.peak = actual_t[p];
  int i = S.mark >= 0 ? S.mark : p;
  if (i >= 0) {
    ss_fmt_mhz(b, sizeof b, getFrequency(i));
    ss_textf(S_PAD, S_TOP, 0, T_BIG, S.mark >= 0 ? C_ACCENT : C_TEXT, C_BG, SW / 2, b);
    plot_printf(b, sizeof b, "%.1f dBm", actual_t[i]);
    ss_textf(SW - S_PAD, S_TOP, 2, T_BIG, S.mark >= 0 ? C_ACCENT : C_TEXT, C_BG, SW / 3, b);
  }
  float top = ss_plot_top(S.peak);
  ss_plot_scales(top);
  ss_plot(ss_px, ss_py, ss_pw, ss_ph, top);
  S.live = true;
}

static void ss_scan_start(void) {
  const ss_band_t *bd = ss_bd();
  freq_t m = KHZ(bd->hi - bd->lo) / 20;
  ss_sa(KHZ(bd->lo) - m, KHZ(bd->hi) + m, false);
  S.peak = -200.0f;
  ss_go(SC_SCAN);
}

static void ss_real_step(void);
static void scr_scan(void) {
  char b[40];
  bool real = S.bfor == BF_REAL;
  ss_title(real ? "Is it real? Tap the signal" : "Scan a band", ss_bd()->name);
  ss_plot_area();
  // tap on the plot: marker
  if (S.pass == P_HIT && S.hx >= ss_px && S.hx < ss_px + ss_pw && S.hy >= ss_py && S.hy < ss_py + ss_ph) {
    S.mark = (S.hx - ss_px) * (sweep_points - 1) / (ss_pw - 1);
    S.pass = P_DONE; S.live = true; return;
  }
  if (ss_back()) { ss_open_band_list(S.bfor, SC_HOME); return; }
  if (ss_key(1, "Peak")) { S.mark = ss_peak(true); S.live = true; S.dirty = false; return; }
  if (ss_key(2, "Bands")) { ss_open_band_list(S.bfor, SC_HOME); return; }
  if (ss_key(3, real || S.mark >= 0 ? "Is it real?" : NULL)) {
    if (S.mark < 0) S.mark = ss_peak(true);
    if (S.mark >= 0) { S.fmark = getFrequency(S.mark); S.step = 0; S.verdict = RV_NONE; ss_real_step(); ss_go(SC_REAL); }
    return;
  }
  if (S.pass != P_DRAW) return;
  (void)b;
  ss_scan_body();
}

// Is It Real?: 0 no attenuation, 1 +10 dB attenuation, 2 spur removal on
static void ss_real_step(void) {
  ss_window(S.fmark, 200000);
  set_spur(S.step == 2 ? S_ON : S_OFF);
  if (!ss_need_high(S.fmark)) set_attenuation(S.step == 1 ? 10 : 0);
}
static void ss_real_data(void) {
  if (S.step > 2) return;
  S.lv[S.step] = ss_max_near(S.fmark, 20000);
  S.step++;
  if (S.step <= 2) { ss_real_step(); return; }
  // verdict
  float noise = -200.0f;
  for (int i = 0; i < sweep_points; i++) if (actual_t[i] > noise && (getFrequency(i) + 60000 < S.fmark || getFrequency(i) > S.fmark + 60000)) noise = actual_t[i];
  float d_att = S.lv[1] - S.lv[0], d_spur = S.lv[2] - S.lv[0];
  if (S.lv[0] < noise + 6.0f) S.verdict = RV_GONE;
  else if (ss_need_high(S.fmark)) S.verdict = d_spur < -6.0f ? RV_SPUR : RV_REAL;
  else if (d_att < -3.0f) S.verdict = RV_OVERLOAD;
  else if (d_att > 5.0f) S.verdict = RV_INTERNAL;
  else if (d_spur < -6.0f) S.verdict = RV_SPUR;
  else S.verdict = RV_REAL;
  set_spur(S_AUTO_OFF);
  if (!ss_need_high(S.fmark)) set_auto_attenuation();
}
static void scr_real(void) {
  char b[48];
  ss_title("Is it real?", ss_bd()->name);
  if (ss_back()) { ss_scan_start(); return; }
  ss_key(1, NULL);
  if (ss_key(2, S.verdict ? "Again" : NULL)) { S.step = 0; S.verdict = RV_NONE; ss_real_step(); return; }
  if (ss_key(3, "Home")) { ss_go(SC_HOME); return; }
  if (S.pass != P_DRAW) return;
  int y = S_TOP, cw = SW - 2 * S_PAD;
  ss_fmt_mhz(b, sizeof b, S.fmark);
  ss_textf(SW / 2, y, 1, T_BIG, C_ACCENT, C_BG, cw, b);
  y += LINE_H(T_BIG) + S_PAD;
  static const char *const vt[] = {"Testing...", "REAL SIGNAL", "OVERLOAD", "INSIDE THE tinySA", "IMAGE / SPUR", "NOT SURE"};
  static const char *const v1[] = {"Keep everything still.", "It comes in through the antenna jack.", "A strong signal is mixing inside the tinySA.", "It does not come from the antenna.", "It moved when the tinySA shifted its IF.", "The signal faded or comes and goes."};
  static const char *const v2[] = {"", "", "Add an attenuator or a filter, then retry.", "Ignore it: the tinySA makes it itself.", "Not a real signal at this frequency.", "Try again while it is on the air."};
  pixel_t c = S.verdict == RV_REAL ? C_GOOD : S.verdict == RV_NONE || S.verdict == RV_GONE ? C_ACCENT : C_BAD;
  ss_textf(SW / 2, y, 1, T_BIG, c, C_BG, cw, vt[S.verdict]); y += LINE_H(T_BIG);
  if (S.verdict == RV_NONE) { plot_printf(b, sizeof b, "Step %d of 3", S.step + 1); ss_textf(SW / 2, y, 1, T_SMALL, C_TEXT, C_BG, cw, b); }
  else ss_textf(SW / 2, y, 1, T_SMALL, C_TEXT, C_BG, cw, v1[S.verdict]);
  y += LINE_H(T_SMALL);
  ss_textf(SW / 2, y, 1, T_SMALL, C_TEXT, C_BG, cw, S.verdict ? v2[S.verdict] : "");
  y += LINE_H(T_SMALL);
#ifndef TINYSA4
  freq_t r = S.fmark % 48000000;
  ss_textf(SW / 2, y, 1, T_SMALL, C_MUTED, C_BG, cw, (S.fmark > 1000000 && (r < 100000 || r > 47900000)) ? "Note: a multiple of 48 MHz, the tinySA's own clock." : "");
#else
  ss_textf(SW / 2, y, 1, T_SMALL, C_MUTED, C_BG, cw, S.fmark > NORMAL_MAX_FREQ ? "Note: Ultra range, ghosts are more likely here." : "");
#endif
  S.live = true;
}

//------------------------------------------------------------------------------
// SIGNAL GENERATOR: band, frequency steps, S-meter level, modulation, on/off
//------------------------------------------------------------------------------
static const uint32_t ss_steps[] = {1000, 10000, 100000, 1000000};
static const char *const ss_step_names[] = {"1k", "10k", "100k", "1M"};
static const char *const ss_mod_names[] = {"Mod: off", "Mod: AM", "Mod: FM"};
static const uint8_t ss_mods[] = {MO_NONE, MO_AM, MO_NFM};
// S-meter: S9 = -73 dBm below 30 MHz, -93 dBm above (IARU), 6 dB per S unit
static float ss_gen_dbm(void) {
  float s9 = S.gf < 30000000 ? -73.0f : -93.0f;
  return S.glevel <= 9 ? s9 - 6.0f * (9 - S.glevel) : s9 + 10.0f * (S.glevel - 9);
}
static void ss_gen_apply(void) {
  set_sweep_frequency(ST_CENTER, S.gf);
  set_sweep_frequency(ST_SPAN, 0);
  float l = ss_gen_dbm();
  if (l < level_min()) l = level_min();
  if (l > level_max()) l = level_max();
  set_level(l);
  set_modulation(ss_mods[S.gmod]);
  setting.mute = !S.gon;
  dirty = true;
}
static void ss_gen_start(void) {
  reset_settings(M_GENLOW);
  set_external_gain(0);
  const ss_band_t *bd = ss_bd();
  S.gf = KHZ((bd->lo + bd->hi) / 2 / 10 * 10);
  if (S.glevel == 0) S.glevel = 9;
  S.gon = 0; S.gmod = 0;
  ss_gen_apply();
  sweep_mode = SWEEP_ENABLE;
  ss_go(SC_GEN);
}
static void scr_gen(void) {
  char b[40];
  ss_title("Test a receiver", ss_bd()->name);
  int y = S_TOP, bw = SW / 7, bh = ss_font_h(T_BIG) + 3 * S_PAD;
#ifdef TINYSA4
  ss_line(S_PAD, y, 0, T_SMALL, C_MUTED, "Signal comes out of the output jack (not RF).");
#else
  ss_line(S_PAD, y, 0, T_SMALL, C_MUTED, "Signal comes out of the LOW jack.");
#endif
  y += LINE_H(T_SMALL);
  bool ch = false;
  freq_t st = ss_steps[S.gstep];
  if (ss_btn(S_PAD, y, bw, bh, "<", C_KEY, C_TEXT) && S.gf > st) { S.gf -= st; ch = true; }
  if (ss_btn(SW - S_PAD - bw, y, bw, bh, ">", C_KEY, C_TEXT) && S.gf + st <= maxFreq) { S.gf += st; ch = true; }
  int y2 = y + bh + S_PAD;
  if (ss_btn(S_PAD, y2, bw, bh, "-", C_KEY, C_TEXT) && S.glevel > 1) { S.glevel--; ch = true; }
  if (ss_btn(SW - S_PAD - bw, y2, bw, bh, "+", C_KEY, C_TEXT) && S.glevel < 13) { S.glevel++; ch = true; }
  if (ss_back()) { setting.mute = 1; dirty = true; ss_open_band_list(BF_GEN, SC_HOME); return; }
  if (ss_key(1, ss_mod_names[S.gmod])) { S.gmod = (S.gmod + 1) % 3; ch = true; }
  plot_printf(b, sizeof b, "Step %s", ss_step_names[S.gstep]);
  if (ss_key(2, b)) { S.gstep = (S.gstep + 1) % 4; }
  if (ss_key(3, S.gon ? "Turn OFF" : "Turn ON")) { S.gon = !S.gon; ch = true; }
  if (ch) { ss_gen_apply(); return; }
  if (S.pass != P_DRAW) return;
  int fw = SW - 2 * bw - 4 * S_PAD;
  ss_fmt_mhz(b, sizeof b, S.gf);
  ss_textf(SW / 2, y + (bh - ss_font_h(T_BIG)) / 2, 1, T_BIG, C_ACCENT, C_BG, fw, b);
  if (S.glevel <= 9) plot_printf(b, sizeof b, "S%d  (%d dBm)", S.glevel, (int)ss_gen_dbm());
  else plot_printf(b, sizeof b, "S9+%d  (%d dBm)", (S.glevel - 9) * 10, (int)ss_gen_dbm());
  ss_textf(SW / 2, y2 + (bh - ss_font_h(T_BIG)) / 2, 1, T_BIG, C_TEXT, C_BG, fw, b);
  int y3 = y2 + bh + S_PAD;
  ss_textf(SW / 2, y3, 1, T_BIG, S.gon ? C_GOOD : C_MUTED, C_BG, SW - 2 * S_PAD, S.gon ? "OUTPUT ON" : "output off");
  S.live = true;
}

//------------------------------------------------------------------------------
// RFI HUNT: big meter, max hold, hotter/colder, optional tone (Ultra)
//------------------------------------------------------------------------------
static void scr_hunt_range(void) {
  ss_title("Find noise: range", NULL);
  int y = ss_para(S_TOP, T_SMALL, C_MUTED, "Put the antenna on, then walk around: the meter goes up near the source.");
  int i = ss_grid(SS_RANGES + 1, 2, y, S_KEYS_Y, ss_range_label, -1);
  if (ss_back()) { ss_go(SC_HOME); return; }
  if (i == SS_RANGES) {                                  // a range of your own, to leave out strong stations
    S.manfor = 1;
    if (S.mf1 == 0) ss_man_range();
    ss_go(SC_MAN_SETUP); return;
  }
  if (i >= 0) {
    S.hrange = i;
    if (ss_need_ultra(KHZ(ss_ranges[i].hi))) { S.after_ultra = BF_SCAN; ss_go(SC_ULTRA); return; }
    ss_sa(KHZ(ss_ranges[i].lo), KHZ(ss_ranges[i].hi), true);
    S.maxhold = -200.0f; S.last = -200.0f; S.peak = -200.0f;
    S.sound = (SS_CFG[3] & SSF_SOUND) != 0;
    ss_go(SC_HUNT);
  }
}
static void scr_hunt(void) {
  char b[40];
  ss_title("Find noise", ss_range_label(S.hrange));
  if (ss_back()) {
#ifdef TINYSA4
    pwm_stop();
#endif
    if (S.hrange == SS_RANGES) { S.manfor = 1; ss_go(SC_MAN_SETUP); return; }   // your range: back to its setup
    ss_go(SC_HUNT_RANGE); return;
  }
  if (ss_key(1, "Reset max")) { S.maxhold = -200.0f; return; }
#ifdef TINYSA4
  if (ss_key(2, S.sound ? "Sound: on" : "Sound: off")) {
    S.sound = !S.sound; SS_CFG[3] = S.sound ? (SS_CFG[3] | SSF_SOUND) : (SS_CFG[3] & ~SSF_SOUND);
    if (!S.sound) pwm_stop();
    return;
  }
#else
  ss_key(2, NULL);
#endif
  if (ss_key(3, "Home")) {
#ifdef TINYSA4
    pwm_stop();
#endif
    ss_go(SC_HOME); return;
  }
  if (S.pass != P_DRAW) return;
  int p = ss_peak(true);
  if (p >= 0 && S.newdata) {
    S.last = S.peak; S.peak = actual_t[p]; S.fmark = getFrequency(p);
    if (S.peak > S.maxhold) S.maxhold = S.peak;
#ifdef TINYSA4
    if (S.sound) { int f = 300 + (int)((S.peak + 110.0f) * 30.0f); pwm_start(f < 200 ? 200 : f > 4000 ? 4000 : f); }
#endif
  }
  int y = S_TOP, cw = SW - 2 * S_PAD;
  plot_printf(b, sizeof b, "%d", (int)S.peak);
  int w = ss_text(SW / 2, y, 2, T_HUGE, C_ACCENT, C_BG, b);
  ss_fill(S_PAD, y, SW / 2 - w - S_PAD, ss_font_h(T_HUGE), C_BG);
  int ty = y + ss_font_h(T_HUGE) - ss_font_h(T_BIG), dw = ss_width(T_BIG, "dBm") + 2 * S_PAD;
  ss_text(SW / 2 + S_PAD, ty, 0, T_BIG, C_ACCENT, C_BG, "dBm");
  const char *trend = S.peak > S.last + 3.0f ? "hotter" : S.peak < S.last - 3.0f ? "colder" : "";
  ss_textf(SW / 2 + S_PAD + dw, ty, 0, T_BIG, S.peak > S.last ? C_BAD : C_TRACE, C_BG, SW / 2 - 2 * S_PAD - dw, trend);
  y += ss_font_h(T_HUGE) + S_PAD;
  // meter -110..-10 dBm
  int mh = ss_font_h(T_BIG), mw = cw;
  int v = (int)((S.peak + 110.0f) * mw / 100.0f), m = (int)((S.maxhold + 110.0f) * mw / 100.0f);
  v = v < 0 ? 0 : v > mw ? mw : v; m = m < 0 ? 0 : m > mw - 3 ? mw - 3 : m;
  ss_fill(S_PAD, y, v, mh, C_GOOD);
  ss_fill(S_PAD + v, y, mw - v, mh, C_LINE);
  ss_fill(S_PAD + m, y, 3, mh, C_BAD);
  y += mh + S_PAD;
  ss_fmt_mhz(b, sizeof b, S.fmark);
  ss_textf(S_PAD, y, 0, T_SMALL, C_TEXT, C_BG, cw / 2, b);
  plot_printf(b, sizeof b, "max %d dBm", (int)S.maxhold);
  ss_textf(SW - S_PAD, y, 2, T_SMALL, C_BAD, C_BG, cw / 2, b);
  y += LINE_H(T_SMALL);
  int ph = S_KEYS_Y - y - S_PAD; ph -= ph % 8;
  if (ph >= 24) { S.mark = p; ss_plot(S_PAD, y, cw, ph, ss_plot_top(S.peak)); }
  S.live = true;
}

//------------------------------------------------------------------------------
// HEALTH CHECK: level cal, self test, touch cal, factory reset
//------------------------------------------------------------------------------
#ifdef SS_ONLY
static const char *const ss_hc_items[] = {"Level Cal\nLOW jack", "Level Cal\nHIGH jack", "Self Test", "Touch Cal", "Touch Test", "Frequency\ncal"};
#else
static const char *const ss_hc_items[] = {"Level Cal", "Self Test", "Touch Cal"};
#endif
static const char *ss_hc_label(int i) { return ss_hc_items[i]; }

#ifdef SS_ONLY
// Level Cal and Self Test are the stock routines. They run on the sweep thread and write
// their own messages on the screen ("Calibration complete", "Touch screen to continue"),
// so SpecStik shows a plain dark screen and stays out of the way until they finish.
static uint16_t ss_tdone, ss_tfail;                      // self test results so far, one bit per test
static const char *ss_tcause;                            // what the last failed test said
static void ss_test_line(int i, int status, const char *cause) {
  static const char *const t[] = {"waiting", "PASS", "FAIL", "critical FAIL"};
  char b[40];
  plot_printf(b, sizeof b, "Test %d: %s%s", i + 1, status > 1 && cause ? cause : "", t[status]);
  ss_textf(S_PAD + (i & 1) * (SW / 2), S_PAD + 2 * LINE_H(T_BIG) + (i / 2) * LINE_H(T_SMALL), 0, T_SMALL,
           status == 1 ? RGB565(46,224,127) : status == 0 ? C_WHITE : RGB565(255,80,80), C_BLACK, SW / 2 - 2 * S_PAD, b);
}
static void ss_busy_head(bool cal) {
  ss_fill(0, 0, SW, SH, C_BLACK);
  ss_text(SW / 2, S_PAD, 1, T_BIG, C_WHITE, C_BLACK, cal ? "Level Cal is running" : "Self Test is running");
  ss_text(SW / 2, S_PAD + LINE_H(T_BIG), 1, T_SMALL, C_WHITE, C_BLACK, "Leave the cable connected and wait.");
}
static void ss_handoff(uint8_t mode) {
  S.ret_pending = 1;
  S.scr = SC_BUSY; S.dirty = false; S.live = true; S.bn = 0;
  ss_tdone = ss_tfail = 0; ss_tcause = NULL;
  ss_busy_head(mode == SWEEP_CALIBRATE);
  reset_settings(M_LOW);
  set_external_gain(0);
  background_color = C_BLACK;                            // for the stock routines' own text
  setting.test = 0; setting.test_argument = 0;
  sweep_mode = mode;
}
// From the stock self test, after each numbered test: one line per result
void ss_test_result(int i, int status, const char *cause) {
  if (!S.active || (unsigned)status > 3 || (unsigned)i > 15 || !(sweep_mode & SWEEP_SELFTEST)) return;   // not during Level Cal
  ss_tdone |= 1 << i;
  if (status > 1) { ss_tfail |= 1 << i; ss_tcause = cause; }
  ss_test_line(i, status, cause);
}
// From the stock display test, which fills the screen with test patterns: put the list back
void ss_test_screen(void) {
  if (!S.active || S.scr != SC_BUSY) return;
  ss_busy_head(false);
  for (int i = 0; i < 16; i++)
    if (ss_tdone & (1 << i)) ss_test_line(i, ss_tfail & (1 << i) ? 2 : 1, NULL);
}
#else
static void ss_handoff(uint8_t mode) {                   // run a stock routine, come back after
  S.active = false; S.ret_pending = 1;
  reset_settings(M_LOW);
  set_external_gain(0);
  ili9341_set_background(LCD_BG_COLOR);
  ili9341_clear_screen();
  ui_mode_normal();
  setting.test = 0; setting.test_argument = 0;
  sweep_mode = mode;
}
#endif

// SETTINGS: everything about the tinySA itself in one place, as a list of rows
// with the current value on the right, the way DipStick's menus work
#ifdef TINYSA4
#define SS_SET_N 7                                       // Theme, Brightness, Sound, Ultra mode, Calibrate, Update, Factory reset
#else
#define SS_SET_N 4                                       // the Basic has no brightness control, tone or Ultra mode
#endif
static int ss_set_item(int i) { return (SS_SET_N == 4 && i) ? i + 3 : i; }
static const char *ss_set_row(int i) {
  static const char *const name[] = {"Theme", "Brightness", "Sound", "Ultra mode", "Calibrate", "Update firmware", "Factory reset"};
  static const char *const th[] = {"Day", "Dark", "Blue", "CB safe"};
  static char b[40];
  const char *v = "";
#ifdef TINYSA4
  char n[8];
#endif
  switch (i = ss_set_item(i)) {
  case 0: v = th[SS_THEME]; break;
#ifdef TINYSA4
  case 1: { int k = plot_printf(n, sizeof n - 1, "%d", config._brightness); n[k] = '%'; n[k + 1] = 0; v = n; break; }
  case 2: v = (SS_CFG[3] & SSF_SOUND) ? "On" : "Off"; break;
  case 3: v = config.ultra ? "On" : "Off"; break;
#endif
  case 4: v = config.input_is_calibrated ? "OK" : "Not done"; break;
  case 5: v = SS_VERSION; break;
  }
  plot_printf(b, sizeof b, "%s\t%s", name[i], v);
  return b;
}
static void scr_settings(void) {
  ss_title("Settings", NULL);
  int i = ss_grid(SS_SET_N, 1, S_TOP, S_KEYS_Y, ss_set_row, -1);
  if (i >= 0) switch (ss_set_item(i)) {
  case 0: i = (SS_THEME + 1) & 3; SS_CFG[3] = (SS_CFG[3] & ~6) | (i << 1); TH = ss_themes[i]; break;
#ifdef TINYSA4
  case 1:                                                // 20, 40 ... 100 %, then round again
    config._brightness = config._brightness >= 100 ? 20 : (config._brightness / 20 + 1) * 20;
    lcd_setBrightness(config._brightness);
    break;
  case 2: SS_CFG[3] ^= SSF_SOUND; break;
  case 3:                                                // on: explain first; off: at once
    if (config.ultra) { config.ultra = 0; update_min_max_freq(); }
    else { S.after_ultra = 0xFF; ss_go(SC_ULTRA); return; }
    break;
#endif
  case 4: ss_go(SC_HEALTH); return;
  case 5: ss_go(SC_DFU); return;
  case 6: S.reset_arm = 0; ss_go(SC_HC_RESET); return;
  }
  if (ss_back()) { config_save(); ss_go(SC_HOME); }      // one save for whatever was changed
}

// HELP: one short page for the screen it was opened from (tap the top bar)
static void scr_help(void) {
  const char *t;
  ss_title("Help", NULL);
  int h = S.hscr;
  if (h == SC_BANDS)                                     // a band list: help for the job it was opened for
    h = S.bfor == BF_TX ? SC_TX_LIVE : S.bfor == BF_GEN ? SC_GEN : S.bfor == BF_REAL ? SC_REAL : SC_SCAN;
  switch (h) {
  case SC_TX_POWER: case SC_TX_ATTEN: case SC_TX_BAND: case SC_TX_READY: case SC_TX_LIVE: case SC_TX_REPEAT:
    t = "Is my transmitter clean? Shows your power in watts, and its harmonics: weaker copies of your signal at multiples of its frequency.\n"
        "PASS: inside the limit. CHECK: misses by 3 dB or less. FAIL: over the limit.\nNever connect a radio straight to the tinySA."; break;
  case SC_BANDS: case SC_SCAN: case SC_MANUAL: case SC_MAN_SETUP:
    t = "Left to right is frequency, up is stronger. Tap a signal to mark it. Peak marks the strongest one."; break;
  case SC_REAL:
    t = "Tests whether the marked signal really comes in through the jack, or is made inside the tinySA."; break;
  case SC_GEN:
    t = "A test signal for a receiver, set in S-units. Connect with a cable. Never transmit into the tinySA."; break;
  case SC_HUNT_RANGE: case SC_HUNT:
    t = "Put an antenna on and walk around. The number rises as you get closer to the noise."; break;
  case SC_HOME:
    t = "Tap a job. Back is at the bottom left of every screen. A long press on the jog switch also goes back."; break;
  default:
    t = "Tap a row to change it. Level Cal makes the readings exact. Self Test checks that the tinySA works."; break;
  }
  ss_para(S_TOP, T_BIG, C_TEXT, t);
  if (ss_back()) { S.scr = S.hscr; S.dirty = true; S.live = false; }   // not ss_go(): the marker stays
}

static void scr_health(void) {
  ss_title("Calibrate", NULL);
#ifdef SS_ONLY
  int i = ss_grid(6, 3, S_TOP, S_KEYS_Y, ss_hc_label, -1);
  if (ss_back()) { ss_go(SC_SETTINGS); return; }
  switch (i) {
  case 0: ss_go(SC_HC_CAL); break;
  case 1: ss_sa((freq_t)HIGH_MIN_FREQ_MHZ * 1000000, (freq_t)HIGH_MAX_FREQ_MHZ * 1000000, false); ss_go(SC_CALH); break;
  case 2: ss_go(SC_HC_TEST); break;
  case 3: touch_cal_exec(); ss_go(SC_HEALTH); break;
  case 4: touch_draw_test(); ss_go(SC_HEALTH); break;
  case 5: set_refer_output(2); ss_go(SC_FREQCAL); break;         // 10 MHz on the calibration output
  }
#else
  int i = ss_grid(3, 3, S_TOP, S_KEYS_Y, ss_hc_label, -1);
  if (ss_back()) { ss_go(SC_SETTINGS); return; }
  switch (i) {
  case 0: ss_go(SC_HC_CAL); break;
  case 1: ss_go(SC_HC_TEST); break;
  case 2: touch_cal_exec(); ss_go(SC_HEALTH); break;
  }
#endif
}
static void scr_hc_steps(const char *title, const char *what, uint8_t mode) {
  ss_title(title, NULL);
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "1. Connect the short cable between the two jacks.\n2. Tap Go and wait.\n3. Touch the screen when it says so.");
  ss_para(y, T_SMALL, C_MUTED, what);
  if (ss_back()) { ss_go(SC_HEALTH); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Go")) ss_handoff(mode);
}
static void scr_hc_reset(void) {
  ss_title("Fix my tinySA", NULL);
  int y = ss_para(S_TOP, T_BIG, C_ACCENT, "Back to factory settings");
  y = ss_para(y, T_SMALL, C_TEXT, "Use this when the trace is a flat line or\nthe tinySA ignores changes.");
  ss_para(y, T_SMALL, C_WARN, "Erases all settings, presets and your level\ncalibration. Run Level Cal afterwards.\nThe tinySA restarts.");
  if (ss_back()) { ss_go(SC_SETTINGS); return; }
  ss_key(1, NULL);
  if (ss_key(2, S.reset_arm ? "Cancel" : NULL)) { S.reset_arm = 0; return; }
  if (ss_key(3, S.reset_arm ? "YES, erase" : "Reset...")) {
    if (!S.reset_arm) { S.reset_arm = 1; return; }
    clear_all_config_prop_data();
    NVIC_SystemReset();
  }
}


//------------------------------------------------------------------------------
// MANUAL: a range of your own, set by hand, with a number keypad. On the Basic it
// also stands in for the stock screens that are not in that build.
//------------------------------------------------------------------------------
static const uint16_t ss_rbws[] = {0, 30, 100, 300, 1000, 3000, 6000};      // set_RBW() units: kHz x 10, 0 = auto
#ifdef SS_ONLY
#define SS_HIGH_MIN  ((freq_t)HIGH_MIN_FREQ_MHZ * 1000000)
#define SS_HIGH_MAX  ((freq_t)HIGH_MAX_FREQ_MHZ * 1000000)
#define SS_MAN_LO    (S.minput ? SS_HIGH_MIN : 0)
#define SS_MAN_HI    (S.minput ? SS_HIGH_MAX : DEFAULT_MAX_FREQ)
#define SS_MAN_MHZ   4000
#else
#define SS_MAN_LO    0
#define SS_MAN_HI    (config.ultra ? ULTRA_MAX_FREQ : NORMAL_MAX_FREQ)      // above the normal range only in Ultra mode
#define SS_MAN_MHZ   9999
#endif

static void ss_man_range(void) {                         // the whole range of the chosen jack
  S.mf0 = SS_MAN_LO ? SS_MAN_LO : 100000;
  S.mf1 = SS_MAN_HI;
}
static void ss_man_apply(void) {
  reset_settings(S.minput ? M_HIGH : M_LOW);
  set_unit(U_DBM);
  set_external_gain(0);
  set_sweep_frequency(ST_START, S.mf0);
  set_sweep_frequency(ST_STOP, S.mf1);
  if (!S.minput && S.matt) set_attenuation((S.matt - 1) * 10);
  if (S.mrbw) set_RBW(ss_rbws[S.mrbw]);
  sweep_mode = SWEEP_ENABLE;
  S.peak = -200.0f;
}
static void ss_man_start(void) {
  S.manfor = 0;
  if (S.mf1 == 0) ss_man_range();
  ss_man_apply();
  ss_go(SC_MANUAL);
}
static void ss_keypad(uint8_t target) { S.kt = target; S.kn = 0; S.kb[0] = 0; ss_go(SC_KEYPAD); }

static void scr_manual(void) {
  char b[40];
  if (S.pass == P_DRAW && !S.live) {
    plot_printf(b, sizeof b, "%.3f - %.3f MHz", (float)S.mf0 / 1e6f, (float)S.mf1 / 1e6f);
    ss_title("Manual", b);
  }
  ss_plot_area();
  if (S.pass == P_HIT && S.hx >= ss_px && S.hx < ss_px + ss_pw && S.hy >= ss_py && S.hy < ss_py + ss_ph) {
    S.mark = (S.hx - ss_px) * (sweep_points - 1) / (ss_pw - 1);
    S.pass = P_DONE; S.live = true; return;
  }
  if (ss_back()) { ss_go(SC_HOME); return; }
  if (ss_key(1, "Setup")) { ss_go(SC_MAN_SETUP); return; }
  ss_key(2, NULL);
  if (ss_key(3, "Peak")) { S.mark = ss_peak(true); S.live = true; S.dirty = false; return; }
  if (S.pass != P_DRAW) return;
  ss_scan_body();
}

#ifdef SS_ONLY
static const char *ss_in_label(int i)  { static const char *const t[] = {"LOW jack\n0.1 - 350 MHz", "HIGH jack\n240 - 959 MHz"}; return t[i]; }
#define SS_MAN_ROWS 4
#else
#define SS_MAN_ROWS 3
#endif
static const char *ss_att_label(int i) { static const char *const t[] = {"Atten\nauto", "0 dB", "10 dB", "20 dB", "30 dB"}; return t[i]; }
static const char *ss_rbw_label(int i) { static const char *const t[] = {"RBW\nauto", "3k", "10k", "30k", "100k", "300k", "600k"}; return t[i]; }
static void scr_man_setup(void) {
  char b[40];
  ss_title(S.manfor ? "Find noise: your range" : "Manual: setup", NULL);
  int y = S_TOP, rh = (S_KEYS_Y - S_TOP) / SS_MAN_ROWS, hw = (SW - S_PAD) / 2;
  memcpy(b, "Start\n", 6); ss_fmt_mhz(b + 6, sizeof b - 6, S.mf0);
  if (ss_btn(S_PAD, y, hw - S_PAD, rh - S_PAD, b, C_KEY, C_TEXT)) { ss_keypad(KT_START); return; }
  memcpy(b, "Stop\n", 5); ss_fmt_mhz(b + 5, sizeof b - 5, S.mf1);
  if (ss_btn(S_PAD + hw, y, hw - S_PAD, rh - S_PAD, b, C_KEY, C_TEXT)) { ss_keypad(KT_STOP); return; }
  y += rh;
  S.small = 1;
  int i;
#ifdef SS_ONLY
  i = ss_grid(2, 2, y, y + rh, ss_in_label, S.minput);
  if (i >= 0 && i != S.minput) { S.minput = i; ss_man_range(); }
  y += rh;
  if (S.minput) ss_line(S_PAD, y + S_PAD, 0, T_SMALL, C_MUTED, "The HIGH jack has no attenuator.");
  else
#endif
  { i = ss_grid(5, 5, y, y + rh, ss_att_label, S.matt); if (i >= 0) S.matt = i; }
  y += rh;
  i = ss_grid(7, 7, y, y + rh, ss_rbw_label, S.mrbw);
  if (i >= 0) S.mrbw = i;
  S.small = 0;
  bool done = ss_back();
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Done") || done) {
    ss_man_apply();
    if (S.manfor) {                                      // Find noise on this range
      S.hrange = SS_RANGES;
      S.maxhold = -200.0f; S.last = -200.0f; S.peak = -200.0f;
      S.sound = (SS_CFG[3] & SSF_SOUND) != 0;
      ss_go(SC_HUNT);
    } else ss_go(SC_MANUAL);
  }
}

// "146.52" -> Hz
static freq_t ss_parse_mhz(const char *s) {
  uint32_t mhz = 0, frac = 0, scale = 1000000;
  while (*s >= '0' && *s <= '9') mhz = mhz * 10 + (uint32_t)(*s++ - '0');
  if (*s == '.')
    for (s++; *s >= '0' && *s <= '9' && scale > 1; s++) { scale /= 10; frac += (uint32_t)(*s - '0') * scale; }
  if (mhz > SS_MAN_MHZ) mhz = SS_MAN_MHZ;
  return (freq_t)mhz * 1000000 + frac;
}
#ifdef SS_ONLY
static float ss_parse_num(const char *s) {
  bool neg = *s == '-';
  float v = 0, sc = 1;
  if (neg) s++;
  while (*s >= '0' && *s <= '9') v = v * 10 + (float)(*s++ - '0');
  if (*s == '.')
    for (s++; *s >= '0' && *s <= '9'; s++) { sc *= 0.1f; v += (float)(*s - '0') * sc; }
  return neg ? -v : v;
}
#endif
static freq_t ss_clamp(freq_t f, freq_t lo, freq_t hi) { return f < lo ? lo : f > hi ? hi : f; }

static const char *ss_kp_label(int i) {
  static const char *const t[16] = {"7", "8", "9", "Del", "4", "5", "6", "-", "1", "2", "3", ".", "0", "Clear", "Cancel", "OK"};
  return t[i];
}
static void ss_keypad_done(bool ok) {
  freq_t lo = SS_MAN_LO, hi = SS_MAN_HI;
  switch (S.kt) {
  case KT_START:
    if (ok) { S.mf0 = ss_clamp(ss_parse_mhz(S.kb), lo, hi - 100000); if (S.mf1 <= S.mf0) S.mf1 = ss_clamp(S.mf0 + 1000000, lo, hi); }
    ss_go(SC_MAN_SETUP); break;
  case KT_FREQ: {                                        // Custom in a band list: one frequency, +-500 kHz
    if (!ok) { ss_go(SC_BANDS); break; }
#ifdef TINYSA4
    freq_t top = S.bfor == BF_GEN ? MAX_LOW_OUTPUT_FREQ : (freq_t)ULTRA_MAX_FREQ;
#else
    freq_t top = S.bfor == BF_GEN ? DEFAULT_MAX_FREQ : (freq_t)HIGH_MAX_FREQ_MHZ * 1000000;
#endif
    uint32_t k = (uint32_t)(ss_clamp(ss_parse_mhz(S.kb), 1000000, top - 500000) / 1000);
    ss_custom.lo = k - 500; ss_custom.hi = k + 500;
    plot_printf(ss_cname, sizeof ss_cname, "%d.%03d MHz", (int)(k / 1000), (int)(k % 1000));
    ss_band_chosen(SS_BANDS);
    break;
  }
  case KT_STOP:
    if (ok) { S.mf1 = ss_clamp(ss_parse_mhz(S.kb), lo + 100000, hi); if (S.mf0 >= S.mf1) S.mf0 = S.mf1 > lo + 1000000 ? S.mf1 - 1000000 : lo; }
    ss_go(SC_MAN_SETUP); break;
#ifdef SS_ONLY
  case KT_LEVEL:                                         // HIGH jack level calibration, as the stock "INPUT LEVEL" entry
    if (ok && S.kidx > 0) {
      markers[0].trace = TRACE_ACTUAL;
      markers[0].index = S.kidx;
      set_actual_power(ss_parse_num(S.kb));
      config_save();
    }
    ss_go(SC_HEALTH); break;
  case KT_10MHZ:
    if (ok) set_10mhz(ss_parse_mhz(S.kb));               // ignores anything outside 9 - 11 MHz, saves the config
    set_refer_output(-1);
    ss_go(SC_HEALTH); break;
#endif
  }
}
static void scr_keypad(void) {
  static const char *const tt[] = {"Start frequency, MHz", "Stop frequency, MHz", "Real level of the signal, dBm", "Measured frequency, MHz", "Frequency, MHz"};
  ss_title(tt[S.kt], NULL);
  if (S.pass == P_DRAW) ss_textf(SW / 2, S_TOP, 1, T_BIG, C_ACCENT, C_BG, SW - 2 * S_PAD, S.kn ? S.kb : "_");
  int i = ss_grid(16, 4, S_TOP + LINE_H(T_BIG), SH, ss_kp_label, -1);
  if (i < 0) { if (S.pass == P_DRAW) S.live = true; return; }
  if (i >= 14) { ss_keypad_done(i == 15 && S.kn > 0); return; }
  char c = ss_kp_label(i)[0];
  if (i == 13) S.kn = 0;
  else if (i == 3) { if (S.kn) S.kn--; }
  else if (S.kn < sizeof S.kb - 1 &&
           (c != '-' || (S.kn == 0 && S.kt == KT_LEVEL)) &&
           (c != '.' || !memchr(S.kb, '.', S.kn)))
    S.kb[S.kn++] = c;
  S.kb[S.kn] = 0;
  S.dirty = false; S.live = true; S.newdata = true;      // redraw the number only
}

#ifdef SS_ONLY
static void scr_calh(void) {
  char b[40];
  ss_title("Level Cal: HIGH jack", NULL);
  int y = ss_para(S_TOP, T_SMALL, C_TEXT, "Feed a steady signal of known level into the HIGH jack, for example a signal generator set to -30 dBm. The strongest signal found:");
  int p = ss_peak(true);
  if (ss_back()) { ss_go(SC_HEALTH); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Set level")) { if (p > 0) { S.kidx = p; ss_keypad(KT_LEVEL); } return; }
  if (S.pass != P_DRAW || p < 0) return;
  ss_fmt_mhz(b, sizeof b, getFrequency(p));
  ss_textf(SW / 2, y + S_PAD, 1, T_BIG, C_ACCENT, C_BG, SW - 2 * S_PAD, b);
  plot_printf(b, sizeof b, "reads %.1f dBm", actual_t[p]);
  ss_textf(SW / 2, y + S_PAD + LINE_H(T_BIG), 1, T_BIG, C_TEXT, C_BG, SW - 2 * S_PAD, b);
  ss_para(y + 2 * S_PAD + 2 * LINE_H(T_BIG), T_SMALL, C_MUTED, "Tap Set level and enter the real level of that signal.");
  S.live = true;
}

static void scr_freqcal(void) {
  ss_title("Frequency cal", NULL);
  ss_para(S_TOP, T_BIG, C_TEXT, "A 10 MHz test signal is now on the calibration output.\n1. Measure it with a frequency counter you trust.\n2. Tap Enter and type what you measured.");
  if (ss_back()) { set_refer_output(-1); ss_go(SC_HEALTH); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Enter")) ss_keypad(KT_10MHZ);
}

#endif

static void scr_dfu(void) {
  ss_title("Update mode (DFU)", NULL);
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "For loading firmware over USB.");
  ss_para(y, T_SMALL, C_TEXT, "The screen goes black or white and the tinySA waits for the new firmware. To leave without updating, switch it off and on again.\nYou can also get here by holding the jog switch while switching on."
#ifdef TINYSA4
          "\nOr use the SD card: Expert, STORAGE, UPDATE FIRMWARE."
#endif
          );
  if (ss_back()) { ss_go(SC_SETTINGS); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Enter DFU")) enter_dfu();
}

//------------------------------------------------------------------------------
// ABOUT: credits and the two QR codes (Buy Me a Coffee, Dude Tested on YouTube)
//------------------------------------------------------------------------------
#include "dt_qr.h"
// A QR code on a light square (scanners need the light margin), sc px per module
static void ss_qr(int x, int y, const dt_qr_t *q, int sc) {
  int n = q->n;
  ss_fill(x, y, (n + 4) * sc, (n + 4) * sc, C_WHITE);
  for (int r = 0; r < n; r++)
    for (int c = 0; c < n; ) {
      if (!(q->bits[r * q->stride + c / 8] & (0x80 >> (c & 7)))) { c++; continue; }
      int c0 = c;                                        // a run of dark modules: one fill
      while (c < n && (q->bits[r * q->stride + c / 8] & (0x80 >> (c & 7)))) c++;
      ss_fill(x + (c0 + 2) * sc, y + (r + 2) * sc, (c - c0) * sc, sc, C_BLACK);
    }
}
static void scr_about(void) {
  ss_title("About", NULL);
  int y = ss_para(S_TOP, T_BIG, C_ACCENT, SS_NAME " by Dude Tested");
  y = ss_para(y, T_SMALL, C_TEXT, "So easy a \"Ham Radio Dude\" could do it.");
  y = ss_para(y, T_SMALL, C_MUTED, "Based on tinySA by Erik Kaashoek. GPL v3.\n" VERSION);
#ifdef TINYSA4
  ss_line(SW - S_PAD, y - LINE_H(T_SMALL), 2, T_SMALL, C_MUTED, get_hw_version_text());
#endif
  if (S.pass == P_DRAW && !S.live) {
#ifdef TINYSA4
    int sc = 3;
#else
    int sc = 2;
#endif
    int qs = (dt_qr_coffee.n + 4) * sc, gap = SW / 2;
    int x1 = SW / 4 - qs / 2, x2 = x1 + gap;
    ss_qr(x1, y, &dt_qr_coffee, sc);
    ss_qr(x2, y, &dt_qr_youtube, sc);
    y += qs + S_PAD / 2;
    ss_text(SW / 4, y, 1, T_SMALL, C_TEXT, C_BG, "Buy me a coffee");
    ss_text(SW / 4 + gap, y, 1, T_SMALL, C_TEXT, C_BG, "Subscribe: Dude Tested");
  }
  if (ss_back()) ss_go(SC_HOME);
  ss_key(1, NULL); ss_key(2, NULL);
#ifndef SS_ONLY
  if (ss_key(3, "Expert")) ss_expert();
#endif
}

//------------------------------------------------------------------------------
// Dispatch
//------------------------------------------------------------------------------
static void ss_screen(void) {
  S.bi = 0;
  switch (S.scr) {
  case SC_HOME:       scr_home(); break;
  case SC_TX_POWER:   scr_tx_power(); break;
  case SC_TX_ATTEN:   scr_tx_atten(); break;
  case SC_BANDS:      scr_bands(); break;
  case SC_TX_READY:   scr_tx_ready(); break;
  case SC_TX_LIVE:    scr_tx_live(); break;
  case SC_SCAN:       scr_scan(); break;
  case SC_REAL:       scr_real(); break;
  case SC_GEN:        scr_gen(); break;
  case SC_HUNT_RANGE: scr_hunt_range(); break;
  case SC_HUNT:       scr_hunt(); break;
  case SC_HEALTH:     scr_health(); break;
  case SC_HC_CAL:     scr_hc_steps("Level Cal", "Makes the dBm readings exact. Takes about a minute.", SWEEP_CALIBRATE); break;
  case SC_HC_TEST:    scr_hc_steps("Self Test", "Checks the tinySA works. Takes about a minute.", SWEEP_SELFTEST); break;
  case SC_HC_RESET:   scr_hc_reset(); break;
#ifdef TINYSA4
  case SC_ULTRA:      scr_ultra(); break;
#endif
  case SC_ABOUT:      scr_about(); break;
  case SC_TX_REPEAT:  scr_tx_repeat(); break;
  case SC_SETTINGS:   scr_settings(); break;
  case SC_HELP:       scr_help(); break;
  case SC_MANUAL:     scr_manual(); break;
  case SC_MAN_SETUP:  scr_man_setup(); break;
  case SC_KEYPAD:     scr_keypad(); break;
  case SC_DFU:        scr_dfu(); break;
#ifdef SS_ONLY
  case SC_CALH:       scr_calh(); break;
  case SC_FREQCAL:    scr_freqcal(); break;
#endif
  }
}

static void ss_render(void) {
  if (!S.active) return;
  if (S.dirty) {
    S.dirty = false; S.live = false;
    ss_fill(0, 0, SW, SH, C_BG);
  }
  uint8_t scr = S.scr;
  S.pass = P_DRAW;
  ss_screen();
  S.bn = S.bi;
  S.newdata = false;
  if (S.scr != scr) { S.dirty = true; ss_render(); }  // a draw pass moved to another screen
}

static void ss_hit(int x, int y) {
  if (y >= 0 && y < S_BAR && S.scr != SC_HELP && S.scr != SC_BUSY && S.scr != SC_KEYPAD) {   // top bar: Help
    S.hscr = S.scr; S.scr = SC_HELP; S.focus = 0; S.dirty = true;
    return;
  }
  S.hx = x; S.hy = y;
  S.pass = P_HIT;
  ss_screen();
  S.pass = P_DRAW;
}

static void ss_input(void) {
  if (operation_requested & OP_LEVER) {
    int status = btn_check();
    if (status & EVT_BUTTON_SINGLE_CLICK) {
      if (btn_wait_release() == EVT_BUTTON_DOWN_LONG) {    // long press: Back (Home has none)
        ss_hit(-2, -2);
      }
      else ss_hit(-1, -1);
    }
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
    if (d && S.bn) {
      S.focus = (uint8_t)((S.focus + S.bn + d) % S.bn);
      S.live = false;
      uint8_t f = S.focus;                               // redraw the buttons only
      S.pass = P_DRAW; ss_screen(); S.focus = f;
    }
  }
  if (operation_requested & OP_TOUCH) {
    if (touch_check() == EVT_TOUCH_PRESSED) {
      int x, y;
      touch_position(&x, &y);
      ss_hit(x, y);
      touch_wait_release();
    }
  }
  if (S.active && (S.dirty || S.newdata)) ss_render();
}

//------------------------------------------------------------------------------
// Hooks (ui.c ui_process, plot.c draw_all, main.c start)
//------------------------------------------------------------------------------
// From ui_process(): true when SpecStik handled the input
bool ss_ui_process(void) {
#ifdef __UI_OFF__
  static bool was_off;                                   // a PC has the tinySA: let the stock code wake it
  if (ui_off) { was_off = true; return false; }
  if (was_off) { was_off = false; S.dirty = true; }
#endif
  if (S.ret_pending && sweep_mode == SWEEP_ENABLE && !in_selftest) {   // Level Cal or Self Test has finished
    S.ret_pending = 0;
    S.active = true;
    ss_go(SC_HEALTH);
  }
  if (!S.active) return false;
  ss_input();
  touch_start_watchdog();
  chSysLock();
  operation_requested &= ~(OP_LEVER | OP_TOUCH);
  chSysUnlock();
  return true;
}

// From draw_all(): true when SpecStik owns the screen. Nothing is drawn here: draw_all()
// is also called from deep inside the sweep, where there is very little stack left
// (issue #1). The drawing happens in ss_poll(), at the top of the sweep thread.
bool ss_draw(bool flush) {
  (void)flush;
  return S.active;
}

// From the sweep thread's main loop, once per pass. completed = a sweep just finished.
void ss_poll(bool completed) {
  if (!S.active) return;
#ifdef __UI_OFF__
  if (ui_off) return;
#endif
  if (completed) {
    switch (S.scr) {                                     // only screens that show sweep data
    case SC_TX_LIVE: ss_tx_data(); S.newdata = true; break;
    case SC_REAL:    ss_real_data(); S.newdata = true; break;
    case SC_SCAN: case SC_HUNT: case SC_MANUAL: case SC_CALH: S.newdata = true; break;
    }
  }
  if (S.dirty || S.newdata) ss_render();
}

void ss_enter(void) {
  S.active = true;
  S.mark = -1;
  ss_sa(KHZ(ss_bands[0].lo), KHZ(ss_bands[0].hi), false);   // something harmless to sweep
  ss_go(SC_HOME);
}

void ss_start(void) {
  if (SS_CFG[1] > 99) SS_CFG[1] = 0;
  if (SS_CFG[0] > SS_BANDS) SS_CFG[0] = 0;
  if (SS_CFG[2] > SS_POWERS) SS_CFG[2] = 0;
  TH = ss_themes[SS_THEME];
  S.band = SS_CFG[0] ? SS_CFG[0] - 1 : 0;
  ss_enter();
  ss_render();                                           // Home is on the screen before the first sweep
}

#pragma GCC pop_options
