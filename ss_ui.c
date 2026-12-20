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
#define SS_VERSION "0.8.5-test"
#endif

//------------------------------------------------------------------------------
// Layout
//------------------------------------------------------------------------------
// Most screens are drawn in portrait (the tinySA turned a quarter turn counter-clockwise),
// like DipStick; Check my radio stays landscape. SW and SH follow the way the screen is turned.
static int16_t ss_sw = LCD_WIDTH, ss_sh = LCD_HEIGHT;
static uint8_t ss_port;                                 // how the screen is turned now: 0 landscape, 1 portrait, 2 portrait flipped
#define SW       ss_sw
#define SH       ss_sh
#ifdef TINYSA4
#define S_BAR    24            // status bar
#define S_KEYS   40            // soft key row
#define S_PAD    8
#define S_ROW    44            // list row, at most
#else
#define S_BAR    18
#define S_KEYS   32
#define S_PAD    5
#define S_ROW    34
#endif
#define S_KEYS_Y (SH - S_KEYS)
#define S_TOP    (S_BAR + S_PAD)

// Colours (stock RGB565 macro: already in LCD byte order)
// DipStick's five themes, colour for colour (vna_modules/dt_screens.c), plus one colour
// DipStick has no use for: BAD, for "stop transmitting" and FAIL.
// Stored order keeps earlier choices: 0 Day (the default), 1 DT, 2 Night, 3 CB safe, 4 Phosphor.
enum { K_BG, K_PANEL, K_TEXT, K_STRONG, K_MUTED, K_PARA, K_LINE, K_RULE, K_ACCENT, K_ACCENT_TEXT,
       K_ON_ACCENT, K_GOOD, K_WARN, K_TRACE, K_FILL, K_BAD, K_N };
#define SS_THEMES 5
static const pixel_t ss_themes[SS_THEMES][K_N] = {
  { RGB565(255,255,255), RGB565(241,238,228),RGB565(26,26,26),    RGB565(0,0,0),       RGB565(94,94,94),
    RGB565(42,42,42),    RGB565(138,138,138),RGB565(214,210,198), RGB565(20,70,184),   RGB565(20,70,184),
    RGB565(255,255,255), RGB565(11,122,59),  RGB565(184,80,0),    RGB565(20,70,184),   RGB565(227,234,248),
    RGB565(200,40,40) },                                                                       // DAY
  { RGB565(0,0,0),       RGB565(26,26,26),   RGB565(232,232,232), RGB565(255,255,255), RGB565(140,140,140),
    RGB565(207,207,207), RGB565(90,90,90),   RGB565(38,38,38),    RGB565(255,208,0),   RGB565(255,208,0),
    RGB565(0,0,0),       RGB565(46,224,127), RGB565(255,158,27),  RGB565(255,208,0),   RGB565(23,21,10),
    RGB565(255,59,48) },                                                                       // DT
  { RGB565(0,0,0),       RGB565(22,4,4),     RGB565(200,70,58),   RGB565(255,90,74),   RGB565(122,42,34),
    RGB565(166,58,48),   RGB565(74,20,16),   RGB565(34,8,6),      RGB565(200,40,28),   RGB565(255,106,85),
    RGB565(0,0,0),       RGB565(255,138,112),RGB565(255,106,85),  RGB565(255,90,74),   RGB565(20,3,2),
    RGB565(255,40,20) },                                                                       // NIGHT
  { RGB565(0,0,0),       RGB565(20,26,36),   RGB565(232,232,232), RGB565(255,255,255), RGB565(140,148,158),
    RGB565(207,211,216), RGB565(86,96,108),  RGB565(35,42,51),    RGB565(255,158,27),  RGB565(255,179,71),
    RGB565(0,0,0),       RGB565(77,163,255), RGB565(255,158,27),  RGB565(255,158,27),  RGB565(26,20,10),
    RGB565(240,110,200) },                                                                     // CB SAFE
  { RGB565(2,10,4),      RGB565(10,31,15),   RGB565(108,240,140), RGB565(184,255,200), RGB565(47,122,69),
    RGB565(88,200,116),  RGB565(31,90,48),   RGB565(14,42,22),    RGB565(51,255,102),  RGB565(51,255,102),
    RGB565(2,16,6),      RGB565(184,255,200),RGB565(51,255,102),  RGB565(51,255,102),  RGB565(6,24,11),
    RGB565(255,90,60) },                                                                       // PHOSPHOR
};
static const char *const ss_theme_names[SS_THEMES] = {"DAY", "DT", "NIGHT", "CB SAFE", "PHOSPHOR"};
static const uint8_t ss_theme_next[SS_THEMES] = {4, 2, 0, 1, 3};   // DipStick's order: DT, NIGHT, DAY, PHOSPHOR, CB SAFE
static const pixel_t *TH = ss_themes[0];
#define C_BG     TH[K_BG]
#define C_PANEL  TH[K_PANEL]
#define C_TEXT   TH[K_TEXT]
#define C_STRONG TH[K_STRONG]
#define C_MUTED  TH[K_MUTED]
#define C_PARA   TH[K_PARA]
#define C_LINE   TH[K_LINE]
#define C_RULE   TH[K_RULE]
#define C_ACCENT TH[K_ACCENT]
#define C_ATEXT  TH[K_ACCENT_TEXT]
#define C_ONACC  TH[K_ON_ACCENT]
#define C_GOOD   TH[K_GOOD]
#define C_WARN   TH[K_WARN]
#define C_BAD    TH[K_BAD]
#define C_KEY    TH[K_PANEL]
#define C_TRACE  TH[K_TRACE]
#define C_FILL   TH[K_FILL]
#define C_FOCUS  TH[K_ACCENT]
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
  SC_SETTINGS, SC_MANUAL, SC_MAN_SETUP, SC_KEYPAD, SC_DFU, SC_HELP, SC_GROUPS, SC_EXPERT,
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
  uint8_t band, power, phase, iatt, fclose;          // TX Check; band SS_BANDS = custom
  float atten;                                       // pads fitted, dB (half-dB steps)
  uint8_t gmod, glevel, gstep, gon, gtyped;  // Generator; gtyped: the level was typed (gdbm)
  uint8_t hweak, weak;                       // Check my radio: harmonics lost in the noise (a bit each); carrier seen but too weak
  float gdbm;
  uint8_t hrange, sound, step, verdict;     // RFI Hunt, Is It Real?
  uint8_t reset_arm, small, lastv, hscr;   // hscr: the screen Help was opened from
  uint8_t fresh, ln, kmask, kmask_new, jog;  // jog: the jog switch has moved on this screen (show where it is)      // first draw of a screen; list rows (jog moves in them); soft keys shown
  uint8_t kbi[4];                           // button index of each soft key, for the jog
  char kl[4][12];                           // soft key labels, drawn after the screen
  uint8_t manfor;                           // Manual setup opened for: 0 the Manual graph, 1 Find noise, 2 Is it real?, 3 Scan a band
  uint8_t grp;                              // band group shown in the band list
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
// In three groups, picked in two taps like DipStick's band list. Each group in rising
// frequency. The amateur bands come first and are judged by the amateur limits; the others by the international guide.
static const ss_band_t ss_bands[] = {
  // HF
  {"160m",   1800,    2000}, {"80m",    3500,    4000}, {"60m",    5330,    5410},
  {"40m",    7000,    7300}, {"30m",   10100,   10150}, {"20m",   14000,   14350},
  {"17m",   18068,   18168}, {"15m",   21000,   21450}, {"12m",   24890,   24990},
  {"10m",   28000,   29700},
  // VHF / UHF
  {"6m",    50000,   54000}, {"2m",   144000,  148000}, {"1.25m",222000,  225000},
  {"70cm", 420000,  450000}, {"33cm", 902000,  928000},
#ifdef TINYSA4
  {"23cm",1240000, 1300000}, {"13cm",2300000, 2450000},
#endif
  // Other radios: viewing windows, not legal edges; judged by the international guide
  {"CB 27",   26965,   27405}, {"Airband",118000,  137000}, {"MURS",  151820,  154600},
  {"Marine", 156000,  162025}, {"PMR446", 446000,  446200}, {"GMRS",   462550,  467725},
  {"UHF CB", 476425,  477413},
};
#define SS_BANDS ((int)(sizeof ss_bands / sizeof ss_bands[0]))
#define SS_HF    10
#ifdef TINYSA4
#define SS_HAM   17                                      // amateur bands: 0 .. SS_HAM-1
#else
#define SS_HAM   15
#endif
static const struct { const char *label; uint8_t first, count; } ss_groups[] = {
  {"HF\n160m - 10m", 0, SS_HF},
#ifdef TINYSA4
  {"VHF / UHF\n6m - 13cm", SS_HF, SS_HAM - SS_HF},
#else
  {"VHF / UHF\n6m - 33cm", SS_HF, SS_HAM - SS_HF},
#endif
  {"Other radios\nCB, Air, GMRS", SS_HAM, SS_BANDS - SS_HAM},
};
#define SS_GROUPS 3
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
#define SSF_CEPT  0x08                                  // harmonic limits: CEPT instead of FCC
#define SSF_WFALL 0x80                                  // Settings > Waterfall
#define SSF_HALF  0x80                                  // SS_CFG[1] holds the pads in half dB (older configs: whole dB)
static float ss_cfg_atten(void) { return (SS_CFG[3] & SSF_HALF) ? SS_CFG[1] * 0.5f : SS_CFG[1]; }
static void ss_cfg_set_atten(float a) { SS_CFG[1] = (uint8_t)(a * 2 + 0.5f); SS_CFG[3] |= SSF_HALF; }
static void ss_fmt_db(char *b, int n, float v) {       // "50 dB", or "50.5 dB" when it isn't whole
  int t = (int)(v * 10 + 0.5f);
  if (t % 10) plot_printf(b, n, "%d.%d dB", t / 10, t % 10);
  else plot_printf(b, n, "%d dB", t / 10);
}
#define SS_SCREEN ((SS_CFG[3] >> 5) & 3)                 // Settings > Screen: 0 portrait (jacks up), 1 portrait flipped, 2 landscape
// Harmonics measured by Check my radio: 2nd..5th on the Ultra, 2nd and 3rd on the Basic
#ifdef TINYSA4
#define SS_HARM 4
#else
#define SS_HARM 2
#endif
#define SS_THEME_RAW (((SS_CFG[3] >> 1) & 3) | ((SS_CFG[3] >> 2) & 4))   // flag bits 1, 2 and 4
#define SS_THEME (SS_THEME_RAW < SS_THEMES ? SS_THEME_RAW : 0)
static void ss_set_theme(int i) { SS_CFG[3] = (uint8_t)((SS_CFG[3] & ~0x16) | ((i & 3) << 1) | ((i & 4) << 2)); TH = ss_themes[i]; }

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
static void ss_go(uint8_t scr) { S.scr = scr; S.focus = 0; S.dirty = true; S.live = false; S.mark = -1; S.fresh = 1; S.jog = 0; }

// Outline of a box, t px thick
static void ss_frame(int x, int y, int w, int h, int t, pixel_t c) {
  ss_fill(x, y, w, t, c); ss_fill(x, y + h - t, w, t, c);
  ss_fill(x, y, t, h, c); ss_fill(x + w - t, y, t, h, c);
}
// Same name kept for the few filled panels (verdict banner): DipStick's are square
#define ss_rfill ss_fill
// Small triangles: dir 0 down, 1 up, 2 right
static void ss_tri(int cx, int cy, int s, int dir, pixel_t c) {
  for (int i = 0; i < s; i++) {
    int half = (dir == 2 ? s - i : s - i) ;
    if (dir == 0) ss_fill(cx - half, cy - s / 2 + i, 2 * half, 1, c);
    else if (dir == 1) ss_fill(cx - half, cy + s / 2 - i, 2 * half, 1, c);
    else ss_fill(cx - s / 2 + i, cy - half, 1, 2 * half, c);
  }
}
static void ss_upper(char *d, const char *s, int n) {   // DipStick writes keys and titles in capitals
  int i = 0;
  for (; s[i] && i < n - 1; i++) d[i] = (s[i] >= 'a' && s[i] <= 'z') ? s[i] - 32 : s[i];
  d[i] = 0;
}

// A button: drawn in the draw pass, returns true when tapped or jog-pressed.
// DipStick's look: a flat panel with a thin border; the chosen one filled with the accent.
static bool ss_btn(int x, int y, int w, int h, const char *label, pixel_t bg, pixel_t fg) {
  int i = S.bi++;
  if (S.pass == P_DRAW) {
    if (S.live) return false;
    ss_fill(x, y, w, h, bg);
    if (i == S.focus && S.jog) ss_frame(x, y, w, h, 2, C_ACCENT);
    else if (bg != C_ACCENT) ss_frame(x, y, w, h, 1, C_LINE);
    char l2[24];                                         // "line 1\nline 2"
    const char *nl = strchr(label, '\n');
    int n1 = nl ? nl - label : (int)strlen(label), lines = nl ? 2 : 1;
    if (n1 > (int)sizeof l2 - 1) n1 = sizeof l2 - 1;
    memcpy(l2, label, n1); l2[n1] = 0;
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

// Soft keys along the bottom, the way DipStick lays them out: the way out (key 0, Back)
// at the far right, the main action (key 3) just left of it in the accent colour, keys 1
// and 2 in order on the left. Only the keys in use are shown, sharing the width.
// Labels are kept and the row is drawn after the screen (ss_keys_draw), so the layout
// is known before anything is drawn; a tap uses the layout on the screen.
// "v" and "^" draw as triangles (move down and up a list).
static const uint8_t ss_korder[4] = {1, 2, 3, 0};
static void ss_kgeom(uint8_t mask, int k, int *x, int *w) {
  int n = 0, pos = -1;
  for (int j = 0; j < 4; j++) if (mask & (1 << ss_korder[j])) { if (ss_korder[j] == k) pos = n; n++; }
  int u = n ? SW / n : SW;
  *x = pos * u; *w = pos == n - 1 ? SW - *x : u;
}
static bool ss_key(int k, const char *label) {
  int i = S.bi++;
  S.kbi[k] = (uint8_t)i;
  if (!label) { S.kl[k][0] = 0; return false; }
  ss_upper(S.kl[k], label, sizeof S.kl[k]);
  S.kmask_new |= 1 << k;
  if (S.pass != P_HIT || !(S.kmask & (1 << k))) return false;
  int x, w;
  ss_kgeom(S.kmask, k, &x, &w);
  bool hit = (S.hx == -1) ? (i == S.focus) : (S.hx >= x && S.hx < x + w && S.hy >= S_KEYS_Y && S.hy < SH);
  if (hit) { S.pass = P_DONE; S.dirty = true; S.live = false; }
  return hit;
}
static void ss_keys_draw(bool live) {
  uint8_t m = S.kmask_new;
  S.kmask = m; S.kmask_new = 0;
  if (live || !m) return;
  ss_fill(0, S_KEYS_Y, SW, 1, C_ACCENT);
  ss_fill(0, S_KEYS_Y + 1, SW, S_KEYS - 1, C_BG);
  for (int k = 0; k < 4; k++) {
    if (!(m & (1 << k))) continue;
    int x, w;
    ss_kgeom(m, k, &x, &w);
    bool main = k == 3 && strcmp(S.kl[k], "MENU");       // MENU (back to the main menu) is never the main action
    int bx = x + 2, bw = w - 4, by = S_KEYS_Y + 4, bh = S_KEYS - 7;
    pixel_t bg = main ? C_ACCENT : C_PANEL, fg = main ? C_ONACC : C_ATEXT;
    ss_fill(bx, by, bw, bh, bg);
    if (S.kbi[k] == S.focus && S.jog) ss_frame(bx, by, bw, bh, 2, main ? C_STRONG : C_ACCENT);
    else if (!main) ss_frame(bx, by, bw, bh, 1, C_LINE);
    const char *l = S.kl[k];
    if ((l[0] == 'V' || l[0] == '^') && !l[1]) ss_tri(x + w / 2, by + bh / 2, S_KEYS / 5, l[0] == 'V' ? 0 : 1, fg);
    else ss_text(x + w / 2, by + (bh - ss_font_h(T_SMALL)) / 2, 1, T_SMALL, fg, bg, l);
  }
}
static bool ss_back_at(int k) {                         // also answers a long press on the jog switch
  bool r = ss_key(k, "Back");
  if (S.pass == P_HIT && S.hx == -2) { S.pass = P_DONE; S.dirty = true; S.live = false; return true; }
  return r;
}
static bool ss_back(void) { return ss_back_at(0); }

// Status bar, as DipStick's: the DT mark, the title in capitals, a "?" box (tap the bar
// for Help), then cells from the right edge: battery, calibration, and one more if given
static int ss_cell(int r, const char *s, pixel_t c) {
  int w = ss_width(T_SMALL, s) + 2 * S_PAD;
  r -= w;
  ss_text(r + S_PAD, (S_BAR - 1 - ss_font_h(T_SMALL)) / 2, 0, T_SMALL, c, C_BG, s);
  ss_fill(r, 0, 1, S_BAR - 1, C_LINE);
  return r;
}
static void ss_title(const char *t, const char *right) {
  if (S.pass != P_DRAW || S.live) return;
  char b[40];
  int mw = ss_width(T_SMALL, "DT") + 2 * S_PAD, ty = (S_BAR - 1 - ss_font_h(T_SMALL)) / 2;
  ss_fill(0, 0, SW, S_BAR - 1, C_BG);
  ss_fill(0, S_BAR - 1, SW, 1, C_LINE);
  ss_fill(0, 0, mw, S_BAR - 1, C_ACCENT);
  ss_text(mw / 2, ty, 1, T_SMALL, C_ONACC, C_ACCENT, "DT");
  int r = SW, v = adc_vbat_read();                       // battery: a rough percentage from its voltage
  if (v > 0) {
    int pc = (v - 3300) / 9;
    pc = pc < 0 ? 0 : pc > 100 ? 100 : pc;
    int n = plot_printf(b, sizeof b - 1, "%d", pc);
    b[n] = '%'; b[n + 1] = 0;
    r = ss_cell(r, b, pc < 15 ? C_BAD : C_TEXT);
  }
  r = ss_cell(r, config.input_is_calibrated ? "CAL OK" : "NO CAL", config.input_is_calibrated ? C_TEXT : C_WARN);
  // one more cell only if the whole title still fits; then the title, cut short if it
  // must be, and the "?" box
  int qw = S.scr != SC_HELP ? ss_font_h(T_SMALL) + 6 : 0;
  ss_upper(b, t, sizeof b);
  if (right && ss_width(T_SMALL, b) + ss_width(T_SMALL, right) + 4 * S_PAD + qw + 4 <= r - mw) r = ss_cell(r, right, C_TEXT);
  int room = r - mw - 2 * S_PAD - qw - 4;
  int n = strlen(b), o = n;
  while (n > 1 && ss_width(T_SMALL, b) > room) b[--n] = 0;
  if (n < o && n > 2) b[n - 1] = '.';
  int x = mw + S_PAD + ss_text(mw + S_PAD, ty, 0, T_SMALL, C_ATEXT, C_BG, b) + 6;
  if (qw) {
    int qs = ss_font_h(T_SMALL) + 4, qy = (S_BAR - 1 - qs) / 2;
    ss_frame(x, qy, qs, qs, 1, C_MUTED);
    ss_text(x + qs / 2, qy + 2, 1, T_SMALL, C_MUTED, C_BG, "?");
  }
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

// Grid of n buttons in cols columns inside the content area; returns the index tapped or -1
static int ss_grid(int n, int cols, int y0, int y1, const char *(*label)(int), int sel) {
  int rows = (n + cols - 1) / cols;
  int gw = (SW - S_PAD) / cols, gh = (y1 - y0) / rows;
  for (int i = 0; i < n; i++) {
    int x = S_PAD + (i % cols) * gw, y = y0 + (i / cols) * gh;
    if (ss_btn(x, y, gw - S_PAD, gh - S_PAD, label(i), i == sel ? C_ACCENT : C_KEY, i == sel ? C_ONACC : C_TEXT)) return i;
  }
  return -1;
}

// A list, as DipStick's menus: one row per item, numbered 01, 02 ..., the name large on
// the left and its value small on the right ("Name\tvalue"; a value starting with '+' is
// drawn in the good colour, '!' in the warning colour). The row the jog is on is lit,
// with the accent bar on the left and an arrow. Tapping a row opens it; so does Open.
// Returns the row opened, or -1. sel: the row to light first.
static int ss_list(int n, int y0, const char *(*label)(int), int sel) {
  if (S.fresh && sel >= 0 && sel < n) S.focus = sel;
  S.ln = n;
  int rh = (S_KEYS_Y - y0) / (n ? n : 1);
  if (rh > S_ROW) rh = S_ROW;
  for (int i = 0; i < n; i++) {
    int y = y0 + i * rh, b = S.bi++;
    if (S.pass == P_HIT) {
      bool hit = S.hx == -1 ? b == S.focus : (S.hy >= y && S.hy < y + rh && S.hy < S_KEYS_Y);
      if (hit) { S.focus = b; S.pass = P_DONE; S.dirty = true; S.live = false; return i; }
      continue;
    }
    if (S.pass != P_DRAW || S.live) continue;
    bool on = b == S.focus;
    pixel_t bg = on ? C_PANEL : C_BG, fg = on ? C_ATEXT : C_TEXT;
    ss_fill(0, y, SW, rh - 1, bg);
    ss_fill(0, y + rh - 1, SW, 1, C_RULE);
    if (on) ss_fill(0, y, 6, rh - 1, C_ACCENT);
    char num[4] = {(char)('0' + (i + 1) / 10), (char)('0' + (i + 1) % 10), 0, 0};
    int x = 2 * S_PAD + 2, sh = ss_font_h(T_SMALL), bh = ss_font_h(T_BIG);
    x += ss_text(x, y + (rh - sh) / 2, 0, T_SMALL, C_MUTED, bg, num) + S_PAD;
    const char *l = label(i), *tab = strchr(l, '\t');
    char nm[24];
    int k = tab ? tab - l : (int)strlen(l);
    if (k > (int)sizeof nm - 1) k = sizeof nm - 1;
    memcpy(nm, l, k); nm[k] = 0;
    int lw = ss_text(x, y + (rh - bh) / 2, 0, T_BIG, fg, bg, nm);
    int r = SW - 2 * S_PAD;
    if (on) { ss_tri(r - 4, y + rh / 2, 6, 2, C_ATEXT); r -= 16; }
    if (tab && tab[1]) {
      const char *v = tab + 1;
      pixel_t vc = *v == '+' ? C_GOOD : *v == '!' ? C_WARN : on ? C_ATEXT : C_MUTED;
      if (*v == '+' || *v == '!') v++;
      if (r - ss_width(T_SMALL, v) > x + lw + S_PAD) ss_text(r, y + (rh - sh) / 2, 2, T_SMALL, vc, bg, v);
    }
  }
  return -1;
}
// The keys under a list: down, up, Open, and Back if there is a way back.
// Returns the row to open (Open pressed), -2 for Back, or -1.
static int ss_list_keys(int n, bool back) {
  if (back ? ss_back() : ss_key(0, NULL)) return -2;
  int f = S.focus < n ? S.focus : 0;
  if (ss_key(1, "v")) { S.focus = (uint8_t)(f + 1 < n ? f + 1 : f); return -1; }
  if (ss_key(2, "^")) { S.focus = (uint8_t)(f > 0 ? f - 1 : 0); return -1; }
  if (ss_key(3, "Open")) return f;
  return -1;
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
static float ss_max_side(freq_t f, freq_t w, bool near) {   // highest level within f +- w, or outside it
  float v = -200.0f;
  for (int i = 0; i < sweep_points; i++) {
    freq_t g = getFrequency(i);
    if ((g + w >= f && g <= f + w) == near && actual_t[i] > v) v = actual_t[i];
  }
  return v;
}
#define ss_max_near(f, w) ss_max_side(f, w, true)

//------------------------------------------------------------------------------
// Spectrum plot, drawn in vertical strips through spi_buffer (with grid, no flicker)
//------------------------------------------------------------------------------
static pixel_t ss_mix(pixel_t a, pixel_t b, int n) {   // n/16 of a over b
  uint16_t A = SS_SWAP(a), B = SS_SWAP(b);
  int r = ((A >> 11) * n + (B >> 11) * (16 - n)) / 16, g = (((A >> 5) & 63) * n + ((B >> 5) & 63) * (16 - n)) / 16;
  int bl = ((A & 31) * n + (B & 31) * (16 - n)) / 16;
  return SS_SWAP((uint16_t)(r << 11 | g << 5 | bl));
}
static void ss_plot(int px, int py, int pw, int ph, float top) {
  pixel_t fill = ss_mix(C_TRACE, C_BG, 6);              // under the trace: the trace colour, faded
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
        if (grid || (x % (pw / 10)) == 0) p = C_RULE;
        if (r >= yv[k]) p = r <= yv[k] + 1 ? C_TRACE : fill;
        if (x == mcol) p = C_ACCENT;
        *b++ = p;
      }
    }
    ili9341_bulk(px + x0, py, c, ph);
  }
}

// Waterfall band under the spectrum, 0 when off. Carved out of the plot area by
// ss_plot_area(), so the frequency labels move down with it.
static int ss_wf_h;

// A level to a waterfall colour: black, blue, magenta, red, then yellow.
static pixel_t ss_wf_colour(float v, float top) {
  int t = (int)((v - top + 80.0f) * 255.0f / 80.0f);      // the same 80 dB the spectrum shows
  if (t < 0) t = 0; else if (t > 255) t = 255;
  int r = t < 96 ? 0 : t < 192 ? (t - 96) * 8 / 3 : 255;
  int g = t < 192 ? 0 : (t - 192) * 4;
  int b = t < 96 ? t * 8 / 3 : t < 192 ? 255 - (t - 96) * 8 / 3 : 0;
  if (g > 255) g = 255;
  return RGB565(r, g, b);
}

// The display's own memory is the history: read the band back, put it down one
// row, then draw the newest sweep along the top. That costs no RAM, which is
// the only reason this fits. Advanced once per sweep, not once per repaint.
static void ss_waterfall(int px, int py, int pw, int ph, float top) {
  if (ph < 2 || pw > SPI_BUFFER_SIZE) return;
  int m = SPI_BUFFER_SIZE / pw;                          // rows that fit the scratch buffer
  if (m > ph - 1) m = ph - 1;
  int y = py + ph - 1 - m;
  for (; y >= py; y -= m) {                              // bottom up, so nothing is moved twice
    ili9341_read_memory(px, y, pw, m, spi_buffer);
    ili9341_bulk(px, y + 1, pw, m);
  }
  for (y += m - 1; y >= py; y--) {                       // rows the blocks did not cover
    ili9341_read_memory(px, y, pw, 1, spi_buffer);
    ili9341_bulk(px, y + 1, pw, 1);
  }
  int n = sweep_points;
  pixel_t *b = spi_buffer;
  for (int x = 0; x < pw; x++) {                         // the newest sweep, binned as ss_plot does
    int i0 = x * (n - 1) / pw, i1 = (x + 1) * (n - 1) / pw;
    float v = -200.0f;
    for (int i = i0; i <= i1 && i < n; i++) if (actual_t[i] > v) v = actual_t[i];
    *b++ = ss_wf_colour(v, top);
  }
  ili9341_bulk(px, py, pw, 1);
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
static const char *ss_band_label(int i) {              // "2m\t144 - 148 MHz"
  static char b[32];
  const ss_band_t *bd = &ss_bands[ss_groups[S.grp].first + i];
  if (bd->hi < 30000) plot_printf(b, sizeof b, "%s\t%d.%03d - %d.%03d", bd->name, (int)(bd->lo / 1000), (int)(bd->lo % 1000), (int)(bd->hi / 1000), (int)(bd->hi % 1000));
  else plot_printf(b, sizeof b, "%s\t%d - %d MHz", bd->name, (int)(bd->lo / 1000), (int)((bd->hi + 999) / 1000));
  return b;
}
static const char *ss_group_label(int i) {             // "HF\n160m - 10m" -> a list row "HF\t160m - 10m"
  static char b[32];
  const char *l = i < SS_GROUPS ? ss_groups[i].label : (S.bfor == BF_SCAN || S.bfor == BF_REAL) ? "Custom\nyour range" : "Custom\nyour frequency";
  strncpy(b, l, sizeof b - 1);
  char *nl = strchr(b, '\n');
  if (nl) *nl = '\t';
  return b;
}
static const char *ss_power_label(int i) {
  static char b[40];
  plot_printf(b, sizeof b, "Up to %s\tabout %d dB of pads", ss_powers[i].name, ss_powers[i].atten);
  return b;
}
static const char *ss_range_label(int i) { return i < SS_RANGES ? ss_ranges[i].name : "Custom range"; }
static const char *ss_range_row(int i) {
  static char b[32];
  if (i == SS_RANGES) return "Custom\tyour range";
  plot_printf(b, sizeof b, "%s\t%d - %d MHz", i == 0 ? "HF" : i == 1 ? "VHF" : "UHF", (int)(ss_ranges[i].lo / 1000), (int)(ss_ranges[i].hi / 1000));
  return b;
}

static void ss_open_band_list(uint8_t purpose, uint8_t back) { S.bfor = purpose; S.back = back; ss_go(SC_GROUPS); }
// Back to the main menu from any screen (the DT mark, or a Menu key), switching off
// whatever the screen had on: generator output, external gain, the Find noise tone
static void ss_menu(void) {
  uint8_t s = S.scr == SC_HELP ? S.hscr : S.scr;
  if (s == SC_GEN) { setting.mute = 1; dirty = true; }
  set_external_gain(0);
#ifdef TINYSA4
  pwm_stop();
#endif
#ifdef SS_ONLY
  if (s == SC_FREQCAL) set_refer_output(-1);
#endif
  ss_go(SC_HOME);
}

#ifndef SS_ONLY
// Leave to the stock tinySA screens
static void ss_orient(uint8_t o);
static void ss_expert(void) {
  ss_orient(0);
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
#ifndef SS_ONLY
static void scr_expert(void) {                           // asked first, so a stray tap or jog press can't leave SpecStik
  ss_title("Expert", NULL);
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "Open the stock tinySA screens?");
  ss_para(y + S_PAD, T_SMALL, C_PARA, "Every setting of the analyzer, for experienced users. To come back to SpecStik, open the stock menu and tap SPECSTIK at the top.");
  if (ss_back()) { ss_go(SC_HOME); return; }
  ss_key(1, NULL); ss_key(2, NULL);
  if (ss_key(3, "Open")) ss_expert();
}
#endif

//------------------------------------------------------------------------------
// HOME
//------------------------------------------------------------------------------
// The main menu, a numbered list as DipStick's. Rows: the jobs, then Manual, Calibrate,
// Settings, and Expert (the stock screens) on the Ultra.
static void ss_man_start(void);
static void ss_man_range(void);
static void ss_keypad(uint8_t target);
enum { KT_START, KT_STOP, KT_LEVEL, KT_10MHZ, KT_FREQ, KT_ATTEN, KT_GLEVEL };
#ifdef SS_ONLY
#define SS_HOME_N 8
#else
#define SS_HOME_N 9
#endif
static const char *ss_home_row(int i) {
  static const char *const name[] = {"Check my radio", "Is it real?", "Scan a band", "Test a receiver", "Find noise",
                                     "Manual", "Calibrate", "Settings", "Expert"};
  static char b[40];
  const char *v = "";
  switch (i) {
  case 0: if (SS_CFG[0] && SS_CFG[2]) { plot_printf(b, sizeof b, "Check my radio\t%s, %s", ss_bands[SS_CFG[0] - 1].name, ss_powers[SS_CFG[2] - 1].name); return b; }
          v = "watts, harmonics"; break;
  case 1: v = "real or ghost"; break;
  case 3: v = "signal out"; break;
  case 4: v = "hunt RFI"; break;
  case 6: v = config.input_is_calibrated ? "+OK" : "!START HERE"; break;
  case 7: v = ss_theme_names[SS_THEME]; break;
  case 8: v = "stock screens"; break;
  }
  plot_printf(b, sizeof b, "%s\t%s", name[i], v);
  return b;
}
static void scr_home(void) {
  ss_title(SS_NAME, SS_VERSION);
  int i = ss_list(SS_HOME_N, S_BAR, ss_home_row, -1);
  int k = ss_list_keys(SS_HOME_N, false);
  if (k >= 0) i = k;
  switch (i) {
  case 0: ss_go(SS_CFG[0] && SS_CFG[1] && SS_CFG[2] ? SC_TX_REPEAT : SC_TX_POWER); break;
  case 1: ss_open_band_list(BF_REAL, SC_HOME); break;
  case 2: ss_open_band_list(BF_SCAN, SC_HOME); break;
  case 3: ss_open_band_list(BF_GEN, SC_HOME); break;
  case 4: ss_go(SC_HUNT_RANGE); break;
  case 5: ss_man_start(); break;
  case 6: ss_go(SC_HEALTH); break;
  case 7: ss_go(SC_SETTINGS); break;
#ifndef SS_ONLY
  case 8: ss_go(SC_EXPERT); break;
#endif
  }
}

//------------------------------------------------------------------------------
// BAND LIST (TX Check, Band Scan, Is It Real?, Generator)
//------------------------------------------------------------------------------
static int ss_band_count(void) {                         // bands in the open group
  int f = ss_groups[S.grp].first, n = ss_groups[S.grp].count;
  if (S.bfor == BF_GEN) {                                // generator: low output only
#ifdef TINYSA4
    freq_t top = MAX_LOW_OUTPUT_FREQ;
#else
    freq_t top = DEFAULT_MAX_FREQ;
#endif
    int k = 0;
    while (k < n && KHZ(ss_bands[f + k].hi) <= top) k++;
    n = k;
  }
  return n;
}
static void ss_band_chosen(int b);
static const char *const ss_job_title[] = {"Check my radio: band", "Scan a band", "Is it real?: band", "Test a receiver: band"};
static void ss_real_setup(void);
static void ss_scan_setup(void);
// First tap: a group of bands, or a frequency of your own
static void scr_groups(void) {
  ss_title(ss_job_title[S.bfor], NULL);
  int last = (int)SS_CFG[0] - 1, g = last < SS_HF ? 0 : last < SS_HAM ? 1 : 2;
  int i = ss_list(SS_GROUPS + 1, S_BAR, ss_group_label, last >= 0 ? g : -1);
  int k = ss_list_keys(SS_GROUPS + 1, true);
  if (k == -2) { ss_go(S.back); return; }
  if (k >= 0) i = k;
  if (i == SS_GROUPS) {                                  // Custom: a range (Scan a band, Is it real?) or one frequency
    if (S.bfor == BF_SCAN) ss_scan_setup();              // asks for the range first, as Is it real? does (issue #24)
    else if (S.bfor == BF_REAL) ss_real_setup();
    else ss_keypad(KT_FREQ);
  } else if (i >= 0) { S.grp = i; ss_go(SC_BANDS); }
}
// Second tap: the band
static void scr_bands(void) {
  ss_title(ss_job_title[S.bfor], ss_groups[S.grp].label[0] == 'H' ? "HF" : S.grp == 1 ? "VHF / UHF" : "Other radios");
  int n = ss_band_count(), f = ss_groups[S.grp].first;
  int i = ss_list(n, S_BAR, ss_band_label, (int)SS_CFG[0] - 1 - f);
  int k = ss_list_keys(n, true);
  if (k == -2) { ss_go(SC_GROUPS); return; }
  if (k >= 0) i = k;
  if (i >= 0) ss_band_chosen(f + i);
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
  y = ss_para(y, T_SMALL, C_PARA, "Pick the next size up. Use FM or CW: a steady carrier.");
  int i = ss_list(SS_POWERS, y, ss_power_label, (int)SS_CFG[2] - 1);
  int k = ss_list_keys(SS_POWERS, true);
  if (k == -2) { ss_go(SC_HOME); return; }
  if (k >= 0) i = k;
  if (i >= 0) {
    S.power = i; SS_CFG[2] = i + 1;
    if (SS_CFG[1] == 0) ss_cfg_set_atten(ss_powers[i].atten / 10 * 10);
    S.atten = ss_cfg_atten();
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
  if (ss_btn(SW - S_PAD * 2 - bw * 2, y, bw, bh, "+1", C_KEY, C_TEXT) && S.atten <= 98.5f) S.atten += 1;
  if (ss_btn(SW - S_PAD - bw, y, bw, bh, "+10", C_KEY, C_TEXT) && S.atten <= 89.5f) S.atten += 10;
  ss_fmt_db(b, sizeof b, S.atten);                       // tap the number to type it, e.g. a pad measured at 50.5 dB
  int nx = S_PAD * 3 + 2 * bw, nw = SW - 2 * nx;
  bool low = S.atten + 5 < need;
  if (ss_btn(nx, y, nw, bh, b, C_PANEL, low ? C_BAD : C_TEXT)) { ss_keypad(KT_ATTEN); return; }
  if (S.pass == P_DRAW) ss_textf(SW / 2, y + bh + 2, 1, T_SMALL, low ? C_BAD : C_MUTED, C_BG, SW / 2, low ? "Too little!" : "Tap the number to type it");
  if (ss_back()) { ss_go(SC_TX_POWER); return; }
  if (ss_key(1, "Menu")) { ss_menu(); return; }
  ss_key(2, NULL);
  if (ss_key(3, "Next")) { ss_cfg_set_atten(S.atten); ss_open_band_list(BF_TX, SC_TX_ATTEN); }
}

static void scr_tx_ready(void) {
  char b[40];
  ss_title("Check my radio 3/3: ready?", ss_bd()->name);
  int y = S_TOP, lh = LINE_H(T_BIG); (void)lh;
#ifdef TINYSA4
  char d[12]; ss_fmt_db(d, sizeof d, S.atten);
  plot_printf(b, sizeof b, "1. Radio, %s pads, RF jack.", d);
#else
  // Arrow at the left edge, pointing at the jack: HIGH is the upper one, LOW the lower
  bool high = ss_need_high(KHZ(ss_bd()->hi));
  if (S.pass == P_DRAW && !S.live) {
    int ay = high ? S_TOP + 10 : S_KEYS_Y - 12;          // LOW: just above the key row
    for (int i = 0; i < 16; i++) ss_fill(i, ay - i / 2, 1, i + 1, C_ACCENT);
    ss_fill(16, ay - 3, 14, 7, C_ACCENT);
    ss_text(34, ay - ss_font_h(T_BIG) / 2, 0, T_BIG, C_ACCENT, C_BG, high ? "HIGH" : "LOW");
  }
  if (high) y += 24;
  char d[12]; ss_fmt_db(d, sizeof d, S.atten);
  plot_printf(b, sizeof b, "1. Radio, %s, %s jack.", d, high ? "HIGH" : "LOW");
#endif
  y = ss_para(y, T_BIG, C_TEXT, b);
  y = ss_para(y, T_BIG, C_TEXT, "2. Tap Start.\n3. Key the radio (FM or CW).");
  ss_para(y, T_SMALL, C_MUTED, "A red screen means: stop and add attenuation.");
  if (ss_back()) { ss_open_band_list(BF_TX, SC_TX_ATTEN); return; }
  if (ss_key(1, "Menu")) { ss_menu(); return; }
  ss_key(2, NULL);
  if (ss_key(3, "Start")) {
    ss_sa(KHZ(ss_bd()->lo) - KHZ(ss_bd()->hi - ss_bd()->lo) / 10,
          KHZ(ss_bd()->hi) + KHZ(ss_bd()->hi - ss_bd()->lo) / 10, false);
    set_external_gain(-(float)S.atten);
    S.iatt = 0;
    if (!ss_need_high(KHZ(ss_bd()->hi))) set_attenuation(0);
    S.phase = 0; S.fclose = 0; S.fund = -200.0f; for (int k = 0; k < SS_HARM; k++) S.h[k] = -200.0f; S.hweak = S.weak = 0;
    S.ffund = 0;
    ss_go(SC_TX_LIVE);
  }
}

// Asked from Home when a setup is remembered: same again, or the three questions
static void scr_tx_repeat(void) {
  char b[48];
  ss_title("Check my radio", NULL);
  S.band = SS_CFG[0] - 1; S.atten = ss_cfg_atten(); S.power = SS_CFG[2] - 1;
  int y = ss_para(S_TOP, T_BIG, C_TEXT, "Same setup as last time?");
  char d[12]; ss_fmt_db(d, sizeof d, S.atten);
  plot_printf(b, sizeof b, "%s radio, %s of pads, %s", ss_powers[S.power].name, d, ss_bd()->name);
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
// The international guide (the same formula as CEPT ERC/REC 74-01 and ITU-R SM.329) is
// used where the amateur rules give no number: above 225 MHz under FCC 97.307, and for
// every radio that isn't on a ham band (Other radios, Custom), since not every user is
// a ham. The screen says when it is the guide and not a rule.
#define SS_GUIDE(f) (S.band >= SS_HAM || (!(SS_CFG[3] & SSF_CEPT) && (f) > 225000000))
static float ss_harm_margin(freq_t f, float fund, float harm) {
  float dbc = fund - harm;
  if ((SS_CFG[3] & SSF_CEPT) || SS_GUIDE(f))            // CEPT ERC/REC 74-01: 43 + 10 log P(W) dBc = fund(dBm) + 13,
    return dbc - ss_min(fund + 13.0f, f < 30000000 ? 50.0f : 70.0f);   // at most 50 dB below 30 MHz, 70 dB above
  if (f < 30000000) return dbc - 43.0f;
  if (f <= 225000000) {
    if (ss_watts(fund) <= 25.0f)                         // 25 W or less: 40 dB and 25 uW, or 10 uW
      return ss_max(ss_min(dbc - 40.0f, -16.0f - harm), -20.0f - harm);
    return dbc - 60.0f;
  }
  return 999.0f;                                         // not reached
}
enum { HV_NONE, HV_PASS, HV_CHECK, HV_FAIL };
static int ss_harm_verdict(freq_t f, float fund, float harm) {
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
    if (in < -60.0f) {                                   // nothing keyed, or a carrier too weak to measure (#28):
      float n = 0;                                       // one that stands 20 dB out of the rest of the band
      for (int i = 0; i < sweep_points; i++) n += actual_t[i];
      S.weak = S.fund > n / sweep_points + 20.0f;
      return;
    }
    S.weak = 0;
    if (in > 0.0f) return;                               // too strong: stay here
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
    // A harmonic is only seen when it stands out of the noise beside it in the same sweep. Else the
    // reading is the tinySA's own floor: the harmonic is somewhere below it, and that is all we know (#27)
    freq_t fh = (freq_t)(S.phase + 1) * S.ffund;
    float v = ss_max_near(fh, 50000);
    uint8_t bit = (uint8_t)(1 << (S.phase - 1));
    S.hweak = v < ss_max_side(fh, 50000, false) + 3.0f ? (S.hweak | bit) : (S.hweak & (uint8_t)~bit);
    S.h[S.phase - 1] = v;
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
  if (ss_key(3, "Menu")) { ss_menu(); return; }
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
    if (S.weak) {                                        // there, but under what this screen needs (#28)
      plot_printf(b, sizeof b, "Seeing %d dBm. This needs -60 dBm.", (int)in);
      ss_textf(SW / 2, y + hh / 3 + LINE_H(T_BIG), 1, T_SMALL, C_WARN, C_BG, cw, b);
      ss_textf(SW / 2, y + hh / 3 + LINE_H(T_BIG) + LINE_H(T_SMALL), 1, T_SMALL, C_MUTED, C_BG, cw, "Take out some attenuation, or use more power.");
    } else {
      ss_textf(SW / 2, y + hh / 3 + LINE_H(T_BIG), 1, T_SMALL, C_MUTED, C_BG, cw, "No signal seen on this band yet.");
      ss_textf(SW / 2, y + hh / 3 + LINE_H(T_BIG) + LINE_H(T_SMALL), 1, T_SMALL, C_MUTED, C_BG, cw, "");
    }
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
  int worst = HV_NONE, pend = 0, cant = 0, ultra = 0, lost = 0;
  static const char *const hn[] = {"2nd", "3rd", "4th", "5th"};
#ifdef TINYSA4
#define HFMT(t) "%s: " t                                 // two columns: 2nd, 3rd | 4th, 5th
#define HUNDER "under %d"
#else
#define HUNDER "under %d dBc"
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
      if (S.hweak & (1 << k)) {                          // in the noise: it is below this, which is a PASS only
        if (hv != HV_PASS) hv = HV_NONE, cant = lost = 1;   // when the noise itself is inside the limit (#27)
        plot_printf(b, sizeof b, hv ? HFMT(HUNDER) : HFMT("can't see it"), hn[k], -(int)(S.fund - S.h[k] + 0.5f));
      } else
        plot_printf(b, sizeof b, HFMT("%d dBc"), hn[k], -(int)(S.fund - S.h[k] + 0.5f));
      if (hv > worst) worst = hv;
      v = vn[hv]; c = hv ? TH[vc[hv]] : C_MUTED;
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
  int state = pend ? 9 : worst * 2 + cant + lost * 16;
  if (state != S.lastv) {
    static const char *const bt[] = {"POWER MEASURED", "YOUR RADIO LOOKS CLEAN", "CLOSE TO THE LIMIT", "HARMONICS TOO STRONG",
                                     "POWER MEASURED", "CLEAN BY THE GUIDE", "CLOSE TO THE GUIDE", "ABOVE THE GUIDE"};
    static const uint8_t bc[] = {K_PANEL, K_GOOD, K_WARN, K_BAD};
    const char *t = pend ? "Measuring harmonics..." : (worst == HV_PASS && cant) ? "CLEAN, AS FAR AS I CAN SEE" : (worst == HV_NONE && lost) ? "CAN'T SEE THE HARMONICS" : bt[worst + (SS_GUIDE(S.ffund) ? 4 : 0)];
    pixel_t bg = TH[bc[pend ? 0 : worst]], fg = (pend || worst == HV_NONE) ? C_TEXT : worst == HV_FAIL ? C_WHITE : C_BG;
    ss_rfill(S_PAD, by, cw, bh, bg);
    ss_text(SW / 2, by + (bh - ss_font_h(T_BIG)) / 2, 1, T_BIG, fg, bg, t);
    S.lastv = state;
  }
  if (worst >= HV_CHECK && !pend)                        // what to do next, on a marked line
    ss_textf(S_PAD, y, 0, T_SMALL, C_TEXT, C_KEY, cw, worst == HV_FAIL ? " Next: add 10 dB, check again. Still FAIL? Fit a filter." :
                                                                           " Next: add 10 dB of attenuation and check again.");
  else
    ss_textf(S_PAD, y, 0, T_SMALL, C_MUTED, C_BG, cw, (lost && !pend) ? "Harmonics lost in the noise. Try 10 dB less attenuation." :
             ultra ? "Turn on Ultra mode in Settings to measure all harmonics." :
             S.band >= SS_HAM ? "International guide used. Check the rules for your radio." :
             (SS_CFG[3] & SSF_CEPT) ? "CEPT ERC/REC 74-01 limits. Check local rules." :
             SS_GUIDE(S.ffund) ? "No US limit above 225 MHz: international guide used." : "US FCC 97.307 limits. Check local rules.");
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
  ss_wf_h = 0;
  if ((SS_CFG[3] & SSF_WFALL) && (S.scr == SC_MANUAL || (S.scr == SC_SCAN && S.bfor != BF_REAL))) {
    int all = ss_ph;
    ss_ph = (all / 2) & ~7;                              // the spectrum keeps whole 10 dB divisions
    ss_wf_h = all - ss_ph;
  }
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
    ss_textf(k == 0 ? ss_px : k == 1 ? ss_px + ss_pw / 2 : ss_px + ss_pw, ss_py + ss_ph + ss_wf_h + 2, k, T_SMALL, C_MUTED, C_BG, ss_pw / 3 - 4, b);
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
  if (ss_wf_h && S.newdata) ss_waterfall(ss_px, ss_py + ss_ph, ss_pw, ss_wf_h, top);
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
  if (ss_key(2, "Menu")) { ss_menu(); return; }
  if (ss_key(3, real || S.mark >= 0 ? (SW < 300 ? "Real?" : "Is it real?") : NULL)) {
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
  if (ss_key(1, "Menu")) { ss_menu(); return; }
  ss_key(2, NULL);
  if (ss_key(3, S.verdict ? "Again" : NULL)) { S.step = 0; S.verdict = RV_NONE; ss_real_step(); return; }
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
  if (S.gtyped) return S.gdbm;                           // typed on the keypad
  float s9 = S.gf < 30000000 ? -73.0f : -93.0f;
  return S.glevel <= 9 ? s9 - 6.0f * (9 - S.glevel) : s9 + 10.0f * (S.glevel - 9);
}
static void ss_gen_apply(void) {
  set_sweep_frequency(ST_CENTER, S.gf);
  set_sweep_frequency(ST_SPAN, 0);
  while (!S.gtyped && S.glevel < 9 && ss_gen_dbm() < level_min()) S.glevel++;   // not below what it can send (#36)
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
  ss_line(S_PAD, y, 0, T_SMALL, C_MUTED, "Signal comes out of the RF jack (not CAL).");
#else
  ss_line(S_PAD, y, 0, T_SMALL, C_MUTED, "Signal comes out of the LOW jack.");
#endif
  y += LINE_H(T_SMALL);
  bool ch = false;
  freq_t st = ss_steps[S.gstep];
  if (ss_btn(S_PAD, y, bw, bh, "<", C_KEY, C_TEXT) && S.gf > st) { S.gf -= st; ch = true; }
  if (ss_btn(SW - S_PAD - bw, y, bw, bh, ">", C_KEY, C_TEXT) && S.gf + st <= maxFreq) { S.gf += st; ch = true; }
  int y2 = y + bh + S_PAD;
  if (ss_btn(S_PAD, y2, bw, bh, "-", C_KEY, C_TEXT) && S.glevel > 1) { S.glevel--; S.gtyped = 0; ch = true; }
  if (ss_btn(SW - S_PAD - bw, y2, bw, bh, "+", C_KEY, C_TEXT) && S.glevel < 13) { S.glevel++; S.gtyped = 0; ch = true; }
  if (ss_back()) { setting.mute = 1; dirty = true; ss_open_band_list(BF_GEN, SC_HOME); return; }
  if (ss_key(1, ss_mod_names[S.gmod])) { S.gmod = (S.gmod + 1) % 3; ch = true; }
  plot_printf(b, sizeof b, "Step %s", ss_step_names[S.gstep]);
  if (ss_key(2, b)) { S.gstep = (S.gstep + 1) % 4; }
  if (ss_key(3, S.gon ? "Turn OFF" : "Turn ON")) { S.gon = !S.gon; ch = true; }
  if (ch) { ss_gen_apply(); return; }
  int fw = SW - 2 * bw - 4 * S_PAD;
  // the level, between - and +: tap it to type a level in dBm. Declared in the hit pass too,
  // or it is drawn but a tap never reaches it (issue #23)
  if (S.gtyped) plot_printf(b, sizeof b, "%.1f dBm", S.gdbm);
  else if (S.glevel <= 9) plot_printf(b, sizeof b, "S%d  (%d dBm)", S.glevel, (int)ss_gen_dbm());
  else plot_printf(b, sizeof b, "S9+%d  (%d dBm)", (S.glevel - 9) * 10, (int)ss_gen_dbm());
  if (ss_btn(S_PAD * 2 + bw, y2, fw, bh, b, C_PANEL, C_TEXT)) { ss_keypad(KT_GLEVEL); return; }
  if (S.pass != P_DRAW) return;
  ss_fmt_mhz(b, sizeof b, S.gf);
  ss_textf(SW / 2, y + (bh - ss_font_h(T_BIG)) / 2, 1, T_BIG, C_ACCENT, C_BG, fw, b);
  int y3 = y2 + bh + S_PAD;
  ss_textf(SW / 2, y3, 1, T_BIG, S.gon ? C_GOOD : C_MUTED, C_BG, SW - 2 * S_PAD, S.gon ? "OUTPUT ON" : "output off");
  ss_textf(SW / 2, y3 + LINE_H(T_BIG), 1, T_SMALL, C_MUTED, C_BG, SW - 2 * S_PAD,   // at the floor: say so (#36)
           ss_gen_dbm() - (S.gtyped ? 0.5f : 6.0f) < level_min() ? "Lowest level it can send. For weaker, add a pad." : "");
  S.live = true;
}

//------------------------------------------------------------------------------
// RFI HUNT: big meter, max hold, hotter/colder, optional tone (Ultra)
//------------------------------------------------------------------------------
static void scr_hunt_range(void) {
  ss_title("Find noise: range", NULL);
  int y = ss_para(S_TOP, T_SMALL, C_PARA, "Put the antenna on, then walk around: the meter goes up near the source.");
  int i = ss_list(SS_RANGES + 1, y, ss_range_row, S.hrange);
  int k = ss_list_keys(SS_RANGES + 1, true);
  if (k == -2) { ss_go(SC_HOME); return; }
  if (k >= 0) i = k;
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
  if (ss_key(3, "Menu")) { ss_menu(); return; }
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
static const char *const ss_hc_items[] = {"Level Cal\tLOW jack", "Level Cal\tHIGH jack", "Self Test\tabout a minute", "Touch Cal\ttap the crosses", "Touch Test\tdraw to check", "Frequency cal\t10 MHz out"};
#define SS_HC_N 6
#else
static const char *const ss_hc_items[] = {"Level Cal\texact dBm", "Self Test\tabout a minute", "Touch Cal\ttap the crosses"};
#define SS_HC_N 3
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
// From the stock routines when they finish, before "Touch screen to continue": the
// title no longer says running (#5). Only the title lines, the results stay.
void ss_busy_done(void) {
  if (!S.active || S.scr != SC_BUSY) return;
  bool cal = !(sweep_mode & SWEEP_SELFTEST);
  ss_fill(0, 0, SW, S_PAD + LINE_H(T_BIG) + LINE_H(T_SMALL), C_BLACK);
  ss_text(SW / 2, S_PAD, 1, T_BIG, C_WHITE, C_BLACK, cal ? "Level Cal finished" : "Self Test finished");
  ss_text(SW / 2, S_PAD + LINE_H(T_BIG), 1, T_SMALL, C_WHITE, C_BLACK, "Touch the screen to go back.");
}
static void ss_orient(uint8_t o);
static void ss_handoff(uint8_t mode) {
  ss_orient(0);                                      // the stock routines draw in landscape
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
  ss_orient(0);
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
// Rows: 0 Theme, 1 Brightness, 2 Sound, 3 Ultra mode, 4 Limits, 5 Calibrate (on the main menu
// now), 6 Update, 7 Factory reset, 8 About
#ifdef TINYSA4
static const uint8_t ss_set_items[] = {0, 9, 10, 1, 2, 3, 4, 6, 7, 8};
#else
static const uint8_t ss_set_items[] = {0, 9, 10, 4, 6, 7, 8};  // the Basic has no brightness control, tone or Ultra mode
#endif
#define SS_SET_N ((int)sizeof ss_set_items)
static int ss_set_item(int i) { return ss_set_items[i]; }
static const char *ss_set_row(int i) {
  static const char *const name[] = {"Theme", "Brightness", "Sound", "Ultra mode", "Limits", "Calibrate", "Firmware", "Factory reset", "About", "Screen", "Waterfall"};
  static char b[40];
  const char *v = "";
#ifdef TINYSA4
  char n[8];
#endif
  switch (i = ss_set_item(i)) {
  case 0: v = ss_theme_names[SS_THEME]; break;
#ifdef TINYSA4
  case 1: { int k = plot_printf(n, sizeof n - 1, "%d", config._brightness); n[k] = '%'; n[k + 1] = 0; v = n; break; }
  case 2: v = (SS_CFG[3] & SSF_SOUND) ? "On" : "Off"; break;
  case 3: v = config.ultra ? "On" : "Off"; break;
#endif
  case 4: v = (SS_CFG[3] & SSF_CEPT) ? "CEPT" : "FCC"; break;
  case 5: v = config.input_is_calibrated ? "OK" : "Not done"; break;
  case 6: v = SS_VERSION; break;
  case 8: v = "credits"; break;
  case 9: v = SS_SCREEN == 0 ? "Portrait" : SS_SCREEN == 1 ? "Flipped" : "Landscape"; break;
  case 10: v = (SS_CFG[3] & SSF_WFALL) ? "On" : "Off"; break;
  }
  plot_printf(b, sizeof b, "%s\t%s", name[i], v);
  return b;
}
static void scr_settings(void) {
  ss_title("Settings", NULL);
  int i = ss_list(SS_SET_N, S_BAR, ss_set_row, -1);
  int k = ss_list_keys(SS_SET_N, true);
  if (k == -2) { config_save(); ss_go(SC_HOME); return; }   // one save for whatever was changed
  if (k >= 0) i = k;
  if (i >= 0) switch (ss_set_item(i)) {
  case 0: ss_set_theme(ss_theme_next[SS_THEME]); break;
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
  case 4: SS_CFG[3] ^= SSF_CEPT; break;
  case 5: ss_go(SC_HEALTH); return;
  case 6: ss_go(SC_DFU); return;
  case 7: S.reset_arm = 0; ss_go(SC_HC_RESET); return;
  case 8: ss_go(SC_ABOUT); return;
  case 9:                                                // portrait, flipped, landscape; the list redraws turned, on this row
    SS_CFG[3] = (uint8_t)((SS_CFG[3] & ~0x60) | (((SS_SCREEN + 1) % 3) << 5));
    ss_go(SC_SETTINGS); S.focus = 1; S.fresh = 0; return;
  case 10: SS_CFG[3] ^= SSF_WFALL; break;
  }
}

static bool ss_tx_scr(uint8_t s);
// HELP: one short page for the screen it was opened from (tap the top bar)
static void scr_help(void) {
  const char *t;
  ss_title("Help", NULL);
  int h = S.hscr;
  if (h == SC_BANDS || h == SC_GROUPS)                   // a band list: help for the job it was opened for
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
    t = "Tap a job, or move with the arrows and tap Open. Back is at the bottom right of every screen, and a long press on the jog switch also goes back. Tap DT at the top left of any screen to come back to this menu; tap the rest of the top bar for help."; break;
  default:
    t = "Tap a row to change it. Level Cal makes the readings exact. Self Test checks that the tinySA works."; break;
  }
  int y = ss_para(S_TOP, T_BIG, C_TEXT, t);
  if (ss_tx_scr(h) && SS_SCREEN < 2)                     // set to portrait, yet this screen is sideways (#14)
    ss_para(y + S_PAD, T_SMALL, C_PARA, "Always sideways, to fit the harmonics table.");
  if (ss_back()) { S.scr = S.hscr; S.dirty = true; S.live = false; }   // not ss_go(): the marker stays
}

static void scr_health(void) {
  ss_title("Calibrate", NULL);
#ifdef SS_ONLY
  int i = ss_list(SS_HC_N, S_BAR, ss_hc_label, -1);
  int k = ss_list_keys(SS_HC_N, true);
  if (k == -2) { ss_go(SC_HOME); return; }
  if (k >= 0) i = k;
  switch (i) {
  case 0: ss_go(SC_HC_CAL); break;
  case 1: ss_sa((freq_t)HIGH_MIN_FREQ_MHZ * 1000000, (freq_t)HIGH_MAX_FREQ_MHZ * 1000000, false); ss_go(SC_CALH); break;
  case 2: ss_go(SC_HC_TEST); break;
  case 3: ss_orient(0); touch_wait_release(); touch_cal_exec(); ss_go(SC_HEALTH); break;   // finger off first, or the tap that opened it is taken as the first cross (#37)
  case 4: ss_orient(0); touch_wait_release(); touch_draw_test(); ss_go(SC_HEALTH); break;
  case 5: set_refer_output(2); ss_go(SC_FREQCAL); break;         // 10 MHz on the calibration output
  }
#else
  int i = ss_list(SS_HC_N, S_BAR, ss_hc_label, -1);
  int k = ss_list_keys(SS_HC_N, true);
  if (k == -2) { ss_go(SC_HOME); return; }
  if (k >= 0) i = k;
  switch (i) {
  case 0: ss_go(SC_HC_CAL); break;
  case 1: ss_go(SC_HC_TEST); break;
  case 2: ss_orient(0); touch_wait_release(); touch_cal_exec(); ss_go(SC_HEALTH); break;   // finger off first (#37)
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
static void ss_real_setup(void) {                        // Is it real? on a start / stop range of your own
  S.manfor = 2;
  if (S.mf1 == 0) ss_man_range();
  ss_go(SC_MAN_SETUP);
}
static void ss_scan_setup(void) {                        // Scan a band on a start / stop range of your own
  S.manfor = 3;
  if (S.mf1 == 0) ss_man_range();
  ss_go(SC_MAN_SETUP);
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
  ss_title(S.manfor == 3 ? "Scan a band: your range" : S.manfor == 2 ? "Is it real?: your range" : S.manfor ? "Find noise: your range" : "Manual: setup", NULL);
  int y = S_TOP, rh = (S_KEYS_Y - S_TOP) / SS_MAN_ROWS, hw = (SW - S_PAD) / 2;
  memcpy(b, "Start\n", 6); ss_fmt_mhz(b + 6, sizeof b - 6, S.mf0);
  if (ss_btn(S_PAD, y, hw - S_PAD, rh - S_PAD, b, C_KEY, C_TEXT)) { ss_keypad(KT_START); return; }
  memcpy(b, "Stop\n", 5); ss_fmt_mhz(b + 5, sizeof b - 5, S.mf1);
  if (ss_btn(S_PAD + hw, y, hw - S_PAD, rh - S_PAD, b, C_KEY, C_TEXT)) { ss_keypad(KT_STOP); return; }
  y += rh;
  S.small = 1;
  int i;
  if (S.manfor == 2) {                                   // Is it real? sets its own jack, attenuation and RBW
    ss_para(y + S_PAD, T_SMALL, C_MUTED, "Type the start and stop of the part of the spectrum where the signal is, then Done. Tap the signal on the graph, then Is it real?");
    goto keys;
  }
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
keys:
  S.small = 0;
  if (ss_back()) {                                       // Back goes back; only Done starts (issue #7)
    if (S.manfor == 1) ss_go(SC_HUNT_RANGE);
    else if (S.manfor >= 2) ss_go(SC_GROUPS);            // Is it real? and Scan a band: back to the list
    else { ss_man_apply(); ss_go(SC_MANUAL); }           // Manual: back to its graph, with the changes
    return;
  }
  if (ss_key(1, "Menu")) { ss_menu(); return; }
  ss_key(2, NULL);
  if (ss_key(3, "Done")) {
    if (S.manfor == 2) {                                 // Is it real? on this range
      uint32_t a = (uint32_t)(S.mf0 / 1000), z = (uint32_t)(S.mf1 / 1000);
      ss_custom.lo = a; ss_custom.hi = z;
      plot_printf(ss_cname, sizeof ss_cname, "%d-%d MHz", (int)(a / 1000), (int)((z + 999) / 1000));
      ss_band_chosen(SS_BANDS);
      return;
    }
    ss_man_apply();
    if (S.manfor == 1) {                                 // Find noise on this range
      S.hrange = SS_RANGES;
      S.maxhold = -200.0f; S.last = -200.0f; S.peak = -200.0f;
      S.sound = (SS_CFG[3] & SSF_SOUND) != 0;
      ss_go(SC_HUNT);
    } else { S.manfor = 0; ss_go(SC_MANUAL); }           // from here on it is the Manual graph's own setup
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
static float ss_parse_num(const char *s) {
  bool neg = *s == '-';
  float v = 0, sc = 1;
  if (neg) s++;
  while (*s >= '0' && *s <= '9') v = v * 10 + (float)(*s++ - '0');
  if (*s == '.')
    for (s++; *s >= '0' && *s <= '9'; s++) { sc *= 0.1f; v += (float)(*s - '0') * sc; }
  return neg ? -v : v;
}
static freq_t ss_clamp(freq_t f, freq_t lo, freq_t hi) { return f < lo ? lo : f > hi ? hi : f; }

static const char *ss_kp_label(int i) {
  static const char *const t[16] = {"7", "8", "9", "Del", "4", "5", "6", "-", "1", "2", "3", ".", "0", "Clear", "Cancel", "OK"};
  return t[i];
}
static void ss_keypad_done(bool ok) {
  freq_t lo = SS_MAN_LO, hi = SS_MAN_HI;
  if (S.manfor == 2) {                                   // Is it real?: anything the tinySA can receive
#ifdef TINYSA4
    lo = 0; hi = (freq_t)ULTRA_MAX_FREQ;
#else
    lo = 0; hi = (freq_t)HIGH_MAX_FREQ_MHZ * 1000000;
#endif
  }
  switch (S.kt) {
  case KT_START:
    if (ok) { S.mf0 = ss_clamp(ss_parse_mhz(S.kb), lo, hi - 100000); if (S.mf1 <= S.mf0) S.mf1 = ss_clamp(S.mf0 + 1000000, lo, hi); }
    ss_go(SC_MAN_SETUP); break;
  case KT_FREQ: {                                        // Custom in a band list: one frequency, +-500 kHz
    if (!ok) { ss_go(SC_GROUPS); break; }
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
  case KT_ATTEN: {                                       // pads in half-dB steps, 0 to 99.5 dB
    if (ok) { float a = ss_parse_num(S.kb); a = a < 0 ? 0 : a > 99.5f ? 99.5f : a; S.atten = (int)(a * 2 + 0.5f) * 0.5f; }
    ss_go(SC_TX_ATTEN); break;
  }
  case KT_GLEVEL:                                        // generator level; set_level() keeps it in range
    if (ok) {
      float l = ss_parse_num(S.kb);
      S.gdbm = l < level_min() ? level_min() : l > level_max() ? level_max() : l;
      S.gtyped = 1; ss_gen_apply();
    }
    ss_go(SC_GEN); break;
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
  static const char *const tt[] = {"Start frequency, MHz", "Stop frequency, MHz", "Real level of the signal, dBm", "Measured frequency, MHz", "Frequency, MHz",
                                   "Pads fitted, dB", "Output level, dBm"};
  ss_title(tt[S.kt], NULL);
  if (S.pass == P_DRAW) ss_textf(SW / 2, S_TOP, 1, T_BIG, C_ACCENT, C_BG, SW - 2 * S_PAD, S.kn ? S.kb : "_");
  int i = ss_grid(16, 4, S_TOP + LINE_H(T_BIG), SH, ss_kp_label, -1);
  if (i < 0) { if (S.pass == P_DRAW) S.live = true; return; }
  if (i >= 14) { ss_keypad_done(i == 15 && S.kn > 0); return; }
  char c = ss_kp_label(i)[0];
  if (i == 13) S.kn = 0;
  else if (i == 3) { if (S.kn) S.kn--; }
  else if (S.kn < sizeof S.kb - 1 &&
           (c != '-' || (S.kn == 0 && (S.kt == KT_LEVEL || S.kt == KT_GLEVEL))) &&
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
  if (ss_key(3, "Enter DFU")) { ss_orient(0); enter_dfu(); }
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
  if (ss_back()) ss_go(SC_SETTINGS);
}

//------------------------------------------------------------------------------
// Dispatch
//------------------------------------------------------------------------------
// Which way the screen is turned: Check my radio (and the band list, keypad and Help
// opened from it) in landscape, everything else in portrait
static bool ss_tx_scr(uint8_t s) {
  return s == SC_TX_POWER || s == SC_TX_ATTEN || s == SC_TX_READY || s == SC_TX_LIVE || s == SC_TX_REPEAT;
}
static uint8_t ss_wants_port(void) {
  uint8_t s = S.scr == SC_HELP ? S.hscr : S.scr;
  if (ss_tx_scr(s)) return 0;
  if (s == SC_KEYPAD && S.kt == KT_ATTEN) return 0;
  if (S.bfor == BF_TX && (s == SC_GROUPS || s == SC_BANDS || (s == SC_KEYPAD && S.kt == KT_FREQ))) return 0;
#ifdef TINYSA4
  if (s == SC_ULTRA && S.after_ultra == BF_TX) return 0;
#endif
  if (s == SC_BUSY || SS_SCREEN >= 2) return 0;
  return SS_SCREEN ? 2 : 1;
}
static void ss_orient(uint8_t o) {                       // sent on every full redraw, in case anything
  ss_port = o;                                           // else has turned the display meanwhile
  ili9341_portrait(o);
  ss_sw = o ? LCD_HEIGHT : LCD_WIDTH;
  ss_sh = o ? LCD_WIDTH : LCD_HEIGHT;
}

static void ss_screen(void) {
  bool live = S.live;                                    // a live redraw leaves the keys alone
  S.bi = 0; S.ln = 0; S.kmask_new = 0;
  switch (S.scr) {
  case SC_HOME:       scr_home(); break;
  case SC_TX_POWER:   scr_tx_power(); break;
  case SC_TX_ATTEN:   scr_tx_atten(); break;
  case SC_GROUPS:     scr_groups(); break;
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
#ifndef SS_ONLY
  case SC_EXPERT:     scr_expert(); break;
#endif
#ifdef SS_ONLY
  case SC_CALH:       scr_calh(); break;
  case SC_FREQCAL:    scr_freqcal(); break;
#endif
  }
  if (S.pass == P_DRAW) ss_keys_draw(live);
}

static void ss_render(void) {
  if (!S.active) return;
  if (S.dirty) {
    S.dirty = false; S.live = false;
    ss_orient(ss_wants_port());
    ss_fill(0, 0, SW, SH, C_BG);
  }
  uint8_t scr = S.scr;
  S.pass = P_DRAW;
  ss_screen();
  S.bn = S.bi;
  S.newdata = false;
  S.fresh = 0;
  if (S.scr != scr) { S.dirty = true; ss_render(); }  // a draw pass moved to another screen
}

static void ss_hit(int x, int y) {
  if (y >= 0 && y < S_BAR && x < 2 * S_BAR && S.scr != SC_HOME && S.scr != SC_BUSY) {   // the DT mark: main menu
    ss_menu(); return;
  }
  if (y >= 0 && y < S_BAR && S.scr != SC_HELP && S.scr != SC_BUSY && S.scr != SC_KEYPAD) {   // the rest of the top bar: Help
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
      else if (!S.jog && !S.ln) {                        // nothing lit yet: the first press shows where the jog is
        S.jog = 1; S.live = false;
        uint8_t f = S.focus; S.pass = P_DRAW; ss_screen(); S.focus = f;
      }
      else ss_hit(-1, -1);
    }
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
    int n = S.ln ? S.ln : S.bn;                          // in a list the jog moves along its rows
    if (d && n) {
      if (S.ln) {                                        // a list: stop at the first and last row, no wrapping round
        int f = S.focus + d;
        S.focus = (uint8_t)(f < 0 ? 0 : f >= n ? n - 1 : f);
      }
      else if (S.jog) S.focus = (uint8_t)((S.focus + n + d) % n);   // the first turn only shows where the jog is
      S.jog = 1;
      S.live = false;
      uint8_t f = S.focus;                               // redraw the buttons only
      S.pass = P_DRAW; ss_screen(); S.focus = f;
    }
  }
  if (operation_requested & OP_TOUCH) {
    if (touch_check() == EVT_TOUCH_PRESSED) {
      int x, y;
      touch_position(&x, &y);
      if (ss_port == 1) { int px = LCD_HEIGHT - 1 - y; y = x; x = px; }   // portrait: a quarter turn clockwise
      if (ss_port == 2) { int px = y; y = LCD_WIDTH - 1 - x; x = px; }    // flipped: a quarter turn the other way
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
