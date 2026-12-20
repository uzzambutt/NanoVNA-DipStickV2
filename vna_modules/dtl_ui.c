/*
 * DipStick Lite: the 2.8" NanoVNA-H (STM32F072, 16 KB RAM, 320x240).
 *
 * Portrait (ports on top, like the H4), drawn straight to the screen with the
 * stock LCD fills and DipStick smooth fonts: the H has no RAM to spare for the
 * H4's display list. Uses H4 themes (defaulting to DAY white), H4 UI icons and
 * graphics (PORT 1/2 calibration diagram, trim/key triangles, wizard badges,
 * backspace arrow, DT logo & QR codes), and (in SMITH=1 builds) Smith and
 * R + jX charts alongside SWR Chart.
 *
 * Included from ui.c, so it uses ui.c's button and touch helpers.
 * GPL v3 or later, like the rest of the firmware.
 */

// Settings kept in the config's spare bytes (same places as the H4 build)
#define L_CFG_PACK   config._reserved[0]   // low nibble: Cable Check coax (0..8) or custom VF[3:0]; high nibble: theme (0..4, 0 = DAY)
#define L_CFG_FLAGS  config._reserved[1]
#define L_CFG_BAND   config._reserved[2]   // last band used + 1 (0 = none); bit5 power-on menu; bit6 VF[5]; bit7 ITU with FLAGS 0x04
#define L_FLAG_ROT_ALT 0x01                // the other portrait orientation
#define L_FLAG_JOG_REV 0x02                // jog direction reversed
#define L_FLAG_ITU0    0x04                // ITU region bit 0 (shared with H4)
#define L_FLAG_VF_B6   0x08                // custom VF bit 6 (Extended Charts build)
#define L_FLAG_METRES  0x20
#define L_FLAG_VF_CUSTOM 0x40              // Cable Check uses custom typed VF (0.30..0.99)
#define L_FLAG_VF_B4   0x80                // custom VF bit 4
#define L_BAND_ITU1    0x80
#define L_BAND_VF_B5   0x40                // custom VF bit 5
#define L_BAND_PWR_MENU 0x20               // power on to the menu, not the last band

// Glyphs outside ASCII in dt_font_big / dt_font_smallb
#ifndef OHM
#define OHM    "\x7f"
#define MDOT   "\x80"
#define MINUS  "\x81"
#define DEG    "\x82"
#define NDASH  "\x83"
#endif

// Portrait: the panel is turned a quarter turn (MADCTL), so the screen is
// LCD_HEIGHT wide and LCD_WIDTH tall. Same rotation values as the H4 build.
void lcd_set_rotation(uint8_t r);
#define L_ROT_PORTRAIT      3
#define L_ROT_PORTRAIT_ALT  1
#define L_W        LCD_HEIGHT              // 240
#define L_H        LCD_WIDTH               // 320
#define L_BAR_H    20                      // H4-style status bar (with 1px bottom border)
#define L_KEYS_Y   282                     // soft keys (with 1px accent top rule)
#define L_KEYS_H   (L_H - L_KEYS_Y)        // 38
#define L_ROW_H    26                      // list rows (fits all 10 menu/settings items on one screen)
#define L_ROWS     ((L_KEYS_Y - L_BAR_H) / L_ROW_H)
#ifdef DT_LITE_SMITH
#define L_FROW_H    31                     // Flipper icon launcher rows (8 crisp size-2 rows + dotted scrollbar)
#define L_FROWS     8
#define L_BAND_Y    (L_BAR_H + 26)
#define L_BAND_ROWS ((L_KEYS_Y - L_BAND_Y) / L_ROW_H)
#endif

// Soft-key icon sentinels (drawn as triangles instead of text, like H4)
#define L_KEY_DOWN "\x01"
#define L_KEY_UP   "\x02"

//------------------------------------------------------------------------------
// H4 Themes (same palettes as dt_screens.c; DAY white is index 0 = default)
//------------------------------------------------------------------------------
typedef struct {
  const char *name;
  pixel_t bg, panel, text, strong, muted, border, rule, accent, accent_text,
          on_accent, good, warn, trace_color, band_fill, two_line, star_on;
} l_theme_t;

#define L_THEME_COUNT 5
#ifdef DT_LITE_SMITH
// NorthernStudios DipStick V2 industrial hardware palettes (PAPER default, plus iconic FLIPPER orange)
static const l_theme_t l_themes[L_THEME_COUNT] = {
  { "PAPER",
    RGB565(245,244,239), RGB565(232,230,223), RGB565(28,28,30),    RGB565(12,12,14),
    RGB565(108,108,112), RGB565(20,20,22),    RGB565(212,210,204), RGB565(255,96,0),
    RGB565(214,68,0),    RGB565(255,255,255), RGB565(0,136,68),    RGB565(210,36,30),
    RGB565(20,20,22),    RGB565(232,230,223), RGB565(255,96,0),    RGB565(255,96,0) },
  { "FLIPPER",
    RGB565(255,140,16),  RGB565(234,118,8),   RGB565(16,12,8),     RGB565(0,0,0),
    RGB565(104,56,8),    RGB565(0,0,0),       RGB565(192,102,12),  RGB565(0,0,0),
    RGB565(0,0,0),       RGB565(255,152,28),  RGB565(0,0,0),       RGB565(124,0,0),
    RGB565(0,0,0),       RGB565(234,118,8),   RGB565(64,34,4),     RGB565(0,0,0) },
  { "CARBON",
    RGB565(14,14,16),    RGB565(26,26,30),    RGB565(224,224,228), RGB565(252,252,254),
    RGB565(132,132,140), RGB565(88,88,98),    RGB565(42,42,48),    RGB565(255,104,12),
    RGB565(255,134,54),  RGB565(14,14,16),    RGB565(52,216,122),  RGB565(255,76,68),
    RGB565(255,122,28),  RGB565(32,24,18),    RGB565(168,96,44),   RGB565(255,104,12) },
  { "MONO",
    RGB565(255,255,255), RGB565(236,236,236), RGB565(20,20,20),    RGB565(0,0,0),
    RGB565(104,104,104), RGB565(0,0,0),       RGB565(208,208,208), RGB565(0,0,0),
    RGB565(0,0,0),       RGB565(255,255,255), RGB565(0,0,0),       RGB565(0,0,0),
    RGB565(0,0,0),       RGB565(232,232,232), RGB565(96,96,96),    RGB565(0,0,0) },
  { "GREEN",
    RGB565(4,12,6),      RGB565(12,28,16),    RGB565(110,236,140), RGB565(186,255,204),
    RGB565(56,128,74),   RGB565(42,148,70),   RGB565(20,52,28),    RGB565(56,244,116),
    RGB565(92,255,144),  RGB565(4,14,6),      RGB565(140,255,176), RGB565(240,200,56),
    RGB565(64,248,124),  RGB565(10,32,16),    RGB565(44,128,68),   RGB565(64,248,124) },
};
#else
static const l_theme_t l_themes[L_THEME_COUNT] = {
  { "DAY",
    RGB565(255,255,255), RGB565(241,238,228), RGB565(26,26,26),    RGB565(0,0,0),
    RGB565(94,94,94),    RGB565(138,138,138), RGB565(214,210,198), RGB565(20,70,184),
    RGB565(20,70,184),   RGB565(255,255,255), RGB565(11,122,59),   RGB565(184,80,0),
    RGB565(20,70,184),   RGB565(227,234,248), RGB565(74,154,108),  RGB565(230,165,0) },
  { "DT",
    RGB565(0,0,0),       RGB565(26,26,26),    RGB565(232,232,232), RGB565(255,255,255),
    RGB565(140,140,140), RGB565(90,90,90),    RGB565(38,38,38),    RGB565(255,208,0),
    RGB565(255,208,0),   RGB565(0,0,0),       RGB565(46,224,127),  RGB565(255,158,27),
    RGB565(255,208,0),   RGB565(23,21,10),    RGB565(47,122,85),   RGB565(255,208,0) },
  { "NIGHT",
    RGB565(0,0,0),       RGB565(22,4,4),      RGB565(200,70,58),   RGB565(255,90,74),
    RGB565(122,42,34),   RGB565(74,20,16),    RGB565(34,8,6),      RGB565(200,40,28),
    RGB565(255,106,85),  RGB565(0,0,0),       RGB565(255,138,112), RGB565(255,106,85),
    RGB565(255,90,74),   RGB565(20,3,2),      RGB565(90,26,20),    RGB565(255,208,0) },
  { "PHOSPHOR",
    RGB565(2,10,4),      RGB565(10,31,15),    RGB565(108,240,140), RGB565(184,255,200),
    RGB565(47,122,69),   RGB565(31,90,48),    RGB565(14,42,22),    RGB565(51,255,102),
    RGB565(51,255,102),  RGB565(2,16,6),      RGB565(184,255,200), RGB565(51,255,102),
    RGB565(51,255,102),  RGB565(6,24,11),     RGB565(31,90,48),    RGB565(255,208,0) },
  { "CB SAFE",
    RGB565(0,0,0),       RGB565(20,26,36),    RGB565(232,232,232), RGB565(255,255,255),
    RGB565(140,148,158), RGB565(86,96,108),   RGB565(35,42,51),    RGB565(255,158,27),
    RGB565(255,179,71),  RGB565(0,0,0),       RGB565(77,163,255),  RGB565(255,158,27),
    RGB565(255,158,27),  RGB565(26,20,10),    RGB565(44,92,140),   RGB565(255,208,0) },
};
#endif
#define L_BAT_LOW_BG RGB565(210, 36, 36)
#define L_BAT_LOW_FG RGB565(255, 255, 255)
#define L_QR_WHITE   RGB565(255, 255, 255)
#define L_QR_BLACK   RGB565(0, 0, 0)

#define L_THEME_IDX  ((L_CFG_PACK >> 4) % L_THEME_COUNT)
static const l_theme_t *T = &l_themes[0];
// Compatibility aliases for simulator tests referencing C_BG / C_TEXT
#define C_BG   (T->bg)
#define C_TEXT (T->text)

enum {
  LV_MENU, LV_CHECK, LV_BANDS, LV_TUNE, LV_CHART, LV_CABLE, LV_COAX,
  LV_CAL_SETUP, LV_CAL_STEP, LV_CAL_DONE, LV_ABOUT, LV_HF, LV_SMITH, LV_RX,
  LV_KEYPAD, LV_SETTINGS,
  LV_TOOLS, LV_LOGMAG, LV_S21, LV_CUSTOM, LV_MATCH, LV_CABLE_LOSS, LV_REF,
  LV_SIGGEN, LV_LCR, LV_TDR, LV_XTAL, LV_ANT_DESIGN, LV_CHOKE
};
// PC link: USB or the board's serial pins, the stock CONNECTION setting. A unit
// that had it on SERIAL before DipStick went in answers nothing over USB, and
// the stock menu that changes it is gone (issue #20), so the menu lists it.
#ifdef DT_LITE_SMITH
// Extended Charts build: 10-row Main Menu + 11-tool RF Lab + 12-row Settings
enum {
  LM_CHECK, LM_TUNE, LM_CHART, LM_SMITH, LM_RX, LM_HF, LM_CABLE, LM_TOOLS, LM_CAL, LM_SET,
  LM_THEME, LM_REFZ, LM_AVG, LM_QREF, LM_GEN, LM_ROT, LM_JOG, LM_PWR, LM_ITU, LM_TOUCH, LM_DFU, LM_ABOUT,
  LM_COUNT
};
#define LM_COAX LM_TOOLS
#define LM_MAIN_N  LM_THEME                // 10 entries on the main menu
#define LM_SET_N   (LM_COUNT - LM_THEME)   // 12 entries under Settings (USB always active)
static const char *const l_menu[LM_COUNT] = {
  "Antenna Check", "Tune Mode", "SWR Chart", "Smith Chart", "R + jX Chart", "Band Scan", "Cable Check", "RF Lab", "Calibrate", "Settings",
  "Theme", "Port Z", "Sweep avg", "Quick Ref", "Generator", "Screen", "Jog", "Power on", "ITU region", "Touch cal", "Firmware", "About"
};
enum {
  LT_ANT_DESIGN, LT_LOGMAG, LT_S21, LT_CHOKE, LT_CUSTOM, LT_MATCH,
  LT_SIGGEN, LT_LCR, LT_TDR, LT_XTAL, LT_COAX, LT_COUNT
};
static const char *const l_tools_menu[LT_COUNT] = {
  "Ant Designer", "LogMag S11", "S21 Through", "Choke Check", "Custom Sweep", "L-Match Calc",
  "Signal Gen", "LCR / SRF", "TDR Fault", "Crystal Test", "Coax Test"
};
#else
#define LM_SMITH (-1)
#define LM_RX    (-1)
#define LM_TOOLS (-1)
#define LM_REFZ  (-1)
#define LM_QREF  (-1)
// One table for both lists: the main menu is the entries up to Settings, and
// the Settings list is the ones after it (LM_THEME on), as on the H4 (issue #97)
enum { LM_CHECK, LM_TUNE, LM_CHART, LM_HF, LM_CABLE, LM_COAX, LM_CAL, LM_SET, LM_THEME, LM_GEN, LM_ROT, LM_JOG, LM_PWR, LM_ITU, LM_LINK, LM_TOUCH, LM_DFU, LM_ABOUT, LM_COUNT };
#define LM_MAIN_N  LM_THEME                // entries on the main menu
#define LM_SET_N   (LM_COUNT - LM_THEME)   // entries under Settings
static const char *const l_menu[LM_COUNT] = {
  "Antenna Check", "Tune Mode", "SWR Chart", "HF Overview", "Cable Check", "Coax Test", "Calibrate", "Settings",
  "Theme", "Generator", "Screen", "Jog", "Power on", "ITU region", "PC link", "Touch cal", "Firmware", "About"
};
#endif

// ITU region, coded as on the H4: 0 or 1 = Region 2, 2 = Region 1, 3 = Region 3
static int l_itu_load(void) {
  int c = ((L_CFG_FLAGS & L_FLAG_ITU0) ? 1 : 0) | ((L_CFG_BAND & L_BAND_ITU1) ? 2 : 0);
  return c == 2 ? DT_ITU_R1 : c == 3 ? DT_ITU_R3 : DT_ITU_R2;
}
static void l_itu_store(int r) {
  L_CFG_FLAGS &= (uint8_t)~L_FLAG_ITU0;
  L_CFG_BAND &= (uint8_t)~L_BAND_ITU1;
  if (r == DT_ITU_R1) L_CFG_BAND |= L_BAND_ITU1;
  else if (r == DT_ITU_R3) { L_CFG_BAND |= L_BAND_ITU1; L_CFG_FLAGS |= L_FLAG_ITU0; }
}

typedef struct { const char *name; freq_t lo, hi; uint8_t slot; } l_calrange_t;
static const l_calrange_t l_cal_ranges[] = {
  {"HF ALL",       1500000,   31000000, 0},
  {"VHF/UHF",     45000000,  475000000, 1},
  {"LoRa/33cm",  800000000, 1000000000, 2},
#ifdef DT_LITE_SMITH
  {"ADS-B/23cm", 940000000, 1300000000, 3},   // 978, 1090, and 23cm (1240-1300 MHz, upstream 824a2a7)
#endif
};
#ifdef DT_LITE_SMITH
#define L_CAL_PRESETS 4
#else
#define L_CAL_PRESETS 3
#endif
static const uint8_t l_cal_type[3] = {CAL_OPEN, CAL_SHORT, CAL_LOAD};
static const char *const l_cal_part[3] = {"OPEN", "SHORT", "LOAD"};

static const struct { const char *name; float vf; } l_coax[] = {
  {"RG-58", 0.66f}, {"RG-8X", 0.78f}, {"RG-213", 0.66f}, {"LMR-240", 0.84f}, {"LMR-400", 0.85f},
  {"RG-174", 0.66f}, {"RG-316", 0.69f}, {"RG-6", 0.85f}, {"RG-59", 0.66f},
};
#define L_COAX_COUNT ((int)(sizeof l_coax / sizeof l_coax[0]))
#define L_CFG_COAX   ((L_CFG_PACK & 0x0F) % L_COAX_COUNT)
static void l_set_theme(int t) { L_CFG_PACK = (uint8_t)((L_CFG_PACK & 0x0F) | (((t) & 0x0F) << 4)); }
#ifdef DT_LITE_SMITH
#define L_LOSS_TBL 12
static const uint8_t l_loss_bands[L_LOSS_TBL] = {0, 1, 3, 5, 7, 9, 10, 11, 12, 13, 17, 18};
static bool l_vf_on(void) { return (L_CFG_FLAGS & L_FLAG_VF_CUSTOM) != 0; }
static int l_vf_hh(void) {
  int v = L_CFG_PACK & 0x0F;
  if (L_CFG_FLAGS & L_FLAG_VF_B4) v |= 0x10;
  if (L_CFG_BAND & L_BAND_VF_B5)  v |= 0x20;
  if (L_CFG_FLAGS & L_FLAG_VF_B6) v |= 0x40;
  if (v < 30) v = 30;
  if (v > 99) v = 99;
  return v;
}
static void l_vf_clear(void) {
  L_CFG_FLAGS &= (uint8_t)~(L_FLAG_VF_CUSTOM | L_FLAG_VF_B4 | L_FLAG_VF_B6);
  L_CFG_BAND  &= (uint8_t)~L_BAND_VF_B5;
}
static void l_vf_save(int hh) {
  if (hh < 30) hh = 30;
  if (hh > 99) hh = 99;
  L_CFG_PACK = (uint8_t)((L_CFG_PACK & 0xF0) | (hh & 0x0F));
  L_CFG_FLAGS = (uint8_t)((L_CFG_FLAGS & ~(L_FLAG_VF_B4 | L_FLAG_VF_B6)) | L_FLAG_VF_CUSTOM |
                          ((hh & 0x10) ? L_FLAG_VF_B4 : 0) | ((hh & 0x40) ? L_FLAG_VF_B6 : 0));
  L_CFG_BAND = (uint8_t)((L_CFG_BAND & ~L_BAND_VF_B5) | ((hh & 0x20) ? L_BAND_VF_B5 : 0));
}
static void l_set_coax(int c) { l_vf_clear(); L_CFG_PACK = (uint8_t)((L_CFG_PACK & 0xF0) | ((c) & 0x0F)); }
static float l_cur_vf(void)   { return l_vf_on() ? l_vf_hh() / 100.0f : l_coax[L_CFG_COAX].vf; }
#else
static void l_set_coax(int c) { L_CFG_PACK = (uint8_t)((L_CFG_PACK & 0xF0) | ((c) & 0x0F)); }
#endif

#define L_KP_LEN   9                       // digits and one point in the number pad
enum { LKP_TUNE = 0, LKP_TARGET = 1, LKP_CUST_START = 2, LKP_CUST_STOP = 3, LKP_VF = 4, LKP_SIGGEN = 5, LKP_DESIGN = 6, LKP_DELAY = 7 };
static const freq_t l_tune_steps[] = {1000, 10000, 100000, 1000000};
#define L_TUNE_STEPS 4

static struct {
  bool active, dirty, have, live;       // dirty: draw it all; live: only what a sweep changed
  uint8_t mode, dfu_armed;
  uint8_t view, sel, top;
  uint8_t cal_range, cal_step, cal_warn, cal_bad;
  uint8_t tune_step, cab_done, saved_coax, about_taps, hf_ok;
  // Coax Test: step 0 length, 1 open, 2 short, 3 results
  uint8_t cx_step, cx_lstep, cx_err;
  int16_t cx_len10;                      // real length in tenths of a foot or metre, 0 = not given
  float cx_z0;
  dt_cable_t cx;
  int16_t marker;                        // SWR / Smith / R+jX / LogMag / S21 marker point
  freq_t tune_f;
  float tune_swr, tune_r, tune_x, tune_best;
  dt_result_t res;
  dt_cable_t cab;
  // Number pad (issue #68): TARGET, Tune freq, Custom Start/Stop, VF, CW, Ant Design, E-Delay
  char kp[L_KP_LEN + 1];
  uint8_t kp_target;                     // LKP_* mode
  const char *kp_err;
#ifdef DT_LITE_SMITH
  uint8_t band_grp, scan_vu, match_from, cust_from, match_stub;
  uint8_t swr_zoom, ghost_env, s21_phase;
  uint8_t sg_on, sg_pwr, tdr_zoom, tdr_ok, tdr_err;
  uint8_t des_type, des_n, des_mat, des_cm, des_top, des_active;
  int16_t mk_ref;                        // Delta Marker reference index (-1 = off)
  freq_t cust_f0, cust_f1, match_f, sg_f, des_freq;
  float match_r, match_x, des_de_m;
  int16_t cab_tbl[L_LOSS_TBL];           // one-way loss in 0.01 dB (-1 = unmeasured)
#endif
} L;
#ifdef DT_LITE_SMITH
// Sweep Hold / Envelope ghost trace (SWR or S21), complex S21 THRU baseline (mag + phase), signed TDR trace
static uint8_t l_ghost[SWEEP_POINTS_MAX];
static freq_t  l_ghost_f0, l_ghost_f1;
static uint8_t l_ghost_n, l_ghost_kind;  // 0 = SWR, 1 = S21 Mag
static int16_t l_s21_ref[SWEEP_POINTS_MAX];
static int16_t l_s21_pref[SWEEP_POINTS_MAX];
static freq_t  l_s21_f0, l_s21_f1;
static uint8_t l_s21_ok;
#define L_TDR_N 81
#define l_tdr (dt_work_buf.tdr)
static float   l_tdr_dmax, l_tdr_pk_m, l_tdr_pk_mag;
#endif

bool dt_ui_active(void) { return L.active; }
// Wait until nothing touches the screen
static void l_touch_wait_up(void) { while (touch_check() != EVT_TOUCH_NONE) chThdSleepMilliseconds(10); }
// After a tap has been handled. A console command waiting for this thread ends the wait: with a
// touch sent over USB, the `release` that lifts it may be queued behind that command (issue #93).
// It also gives up after 2 seconds, so a panel that reads pressed for good cannot freeze the
// screen (suggested by Specter242, pull request #37). A touch that is still down does nothing.
static void l_touch_wait_up_or_cmd(void) {
  for (int t = 0; t < 200 && touch_check() != EVT_TOUCH_NONE && !dt_console_waiting(); t++) chThdSleepMilliseconds(10);
}

static void l_rotate(void) { lcd_set_rotation((L_CFG_FLAGS & L_FLAG_ROT_ALT) ? L_ROT_PORTRAIT_ALT : L_ROT_PORTRAIT); }

#include "dt_fonts.h"
#include "dt_qr.h"

//------------------------------------------------------------------------------
// Drawing helpers. Text uses the H4's smooth fonts (Atkinson Hyperlegible, see
// dt_fonts.h): smallb for size 1, big for 2 to 4, huge digits for size 5.
// There's no screen buffer on the H, so each string is drawn on its own
// background into the stock spi_buffer a few rows at a time and sent to the
// screen: no extra RAM, and it paints its own background (no flicker).
//------------------------------------------------------------------------------
#define L_NOINLINE __attribute__((noinline))
L_NOINLINE static void l_fill(int x, int y, int w, int h, pixel_t c) {
  if (w <= 0 || h <= 0) return;
  background_color = c;
  lcd_fill(x, y, w, h);
}
L_NOINLINE static void l_frame(int x, int y, int w, int h, int t, pixel_t c) {
  l_fill(x, y, w, t, c);
  l_fill(x, y + h - t, w, t, c);
  l_fill(x, y + t, t, h - 2 * t, c);
  l_fill(x + w - t, y + t, t, h - 2 * t, c);
}
L_NOINLINE static void l_fr1(int x, int y, int w, int h) { l_frame(x, y, w, h, 1, T->border); }
L_NOINLINE static void l_hline(int y, pixel_t c) { l_fill(0, y, L_W, 1, c); }
#define L_XY(x, y)            (((uint32_t)(uint16_t)(x) << 16) | (uint16_t)(y))
#ifdef DT_LITE_SMITH
// Compact Flipper-style rounded hardware pill + hard offset shadow (table-driven, ~220 B)
// st: 0=keycap, 1=panel card, 2=input box, 3=accent pill+sh, 4=panel+sh, 5=rule, 6=accent flat, 7=warn, 8=strong+sh
L_NOINLINE static void l_card4(uint32_t xy, uint32_t wh, uint8_t st) {
  static const uint8_t cfg[9] = {
    // bits 0..1: fill (0=bg,1=panel,2=accent,3=strong); bits 2..3: shadow (0..2); bits 4..5: rim (0=bdr,1=rule,2=warn,3=fill)
    0x04, 0x01, 0x08, 0x3A, 0x09, 0x10, 0x32, 0x24, 0x3B
  };
  int x = (int)(xy >> 16), y = (int)(xy & 0xFFFF), w = (int)(wh >> 16), h = (int)(wh & 0xFFFF);
  uint8_t c = cfg[st < 9 ? st : 0];
  int fi = c & 3, sh = (c >> 2) & 3, ri = (c >> 4) & 3;
  pixel_t fill = fi == 0 ? T->bg : fi == 1 ? T->panel : fi == 2 ? T->accent : T->strong;
  pixel_t rim  = ri == 0 ? T->border : ri == 1 ? T->rule : ri == 2 ? T->warn :
                 (st == 3 && T->accent != T->border && L_THEME_IDX == 0 ? T->border : fill);
  pixel_t shc  = (L_THEME_IDX == 2 || L_THEME_IDX == 4) ? T->rule : T->strong;
  if (sh && fill != shc) {
    l_fill(x + 2, y + h, w - 2, sh, shc);
    l_fill(x + w, y + 2, sh, h - 2 + sh, shc);
  }
  l_fill(x + 1, y + 1, w - 2, h - 2, fill);
  l_fill(x + 2, y, w - 4, 1, rim);
  l_fill(x + 2, y + h - 1, w - 4, 1, rim);
  l_fill(x, y + 2, 1, h - 4, rim);
  l_fill(x + w - 1, y + 2, 1, h - 4, rim);
  if (rim != fill) {
    l_fill(x + 1, y + 1, 1, 1, rim); l_fill(x + w - 2, y + 1, 1, 1, rim);
    l_fill(x + 1, y + h - 2, 1, 1, rim); l_fill(x + w - 2, y + h - 2, 1, 1, rim);
    if (st == 7) l_frame(x + 1, y + 1, w - 2, h - 2, 1, T->warn);
  }
}
#define l_card(x, y, w, h, st) l_card4(L_XY((x), (y)), L_XY((w), (h)), (st))
// Crisp 2px industrial hardware plot frame (clean, no neon clutter)
L_NOINLINE static void l_scope_fr(int x, int y, int w, int h) {
  l_frame(x, y, w, h, 1, T->border);
  l_fill(x + 2, y + h, w - 1, 1, T->border);
  l_fill(x + w, y + 2, 1, h - 1, T->border);
}
// 10-block crisp Flipper hardware SWR quality meter
L_NOINLINE static void l_swr_leds(int x, int y, float swr, pixel_t bg) {
  int lit = 0;
  if (swr >= 1.0f && swr < 9.9f) {
    lit = (int)((swr - 1.0f) * 4.0f + 1.5f);
    if (lit < 1) lit = 1;
    if (lit > 10) lit = 10;
  }
  l_frame(x - 2, y - 2, 73, 12, 1, T->border);
  for (int i = 0; i < 10; i++) {
    pixel_t c = i < lit ? (i < 4 ? T->good : i < 7 ? T->accent : T->warn) : T->rule;
    l_fill(x + i * 7, y, 5, 8, c);
    if (i < 9) l_fill(x + i * 7 + 5, y, 2, 8, bg);
  }
}
// Open hardware hero band: clean panel strip + crisp 2px solid ink bottom line (zero nested boxes!)
L_NOINLINE static void l_hero(int h) {
  l_fill(0, L_BAR_H, L_W, h - 2, T->panel);
  l_fill(0, L_BAR_H + h - 2, L_W, 2, T->border);
}
#else
L_NOINLINE static void l_hero(int h) {
  l_fill(0, L_BAR_H, L_W, h - 1, T->panel);
  l_fill(0, L_BAR_H, 4, h - 1, T->accent);
  l_hline(L_BAR_H + h - 1, T->border);
}
#endif

// H4 vector icons (pure l_fill scanlines: 0 extra RAM)
// dir: 0 down, 1 up, 2 right, 3 left
L_NOINLINE static void l_tri(int cx, int cy, int s, int dir, pixel_t c) {
  int span = s + 1, d = s ? s : 1;
  if (dir < 2) {
    int y0 = cy - span / 2;
    for (int r = 0; r < span; r++) {
      int hw = (dir ? r : s - r) * s / d;
      l_fill(cx - hw, y0 + r, hw * 2 + 1, 1, c);
    }
  } else {
    int x0 = cx - span / 2, x1 = cx + span / 2;
    for (int r = -s; r <= s; r++) {
      int ar = r < 0 ? -r : r;
      int len = span - ar * span / d;
      if (len < 1) len = 1;
      l_fill(dir == 2 ? x0 : x1 - len + 1, cy + r, len, 1, c);
    }
  }
}
#define l_tri_down(cx, cy, s, c)  l_tri((cx), (cy), (s), 0, (c))
#define l_tri_up(cx, cy, s, c)    l_tri((cx), (cy), (s), 1, (c))
#define l_tri_right(cx, cy, s, c) l_tri((cx), (cy), (s), 2, (c))
#define l_tri_left(cx, cy, s, c)  l_tri((cx), (cy), (s), 3, (c))
L_NOINLINE static void l_check(int x, int y, int s, int t, pixel_t c) {
  int mx = x + s / 3, my = y + s - s / 5;
  int n1 = mx - x, y0 = y + s / 2;
  for (int i = 0; i <= n1; i++)
    l_fill(x + i, y0 + (my - y0) * i / (n1 ? n1 : 1), t, t, c);
  int n2 = (x + s) - mx;
  for (int i = 0; i <= n2; i++)
    l_fill(mx + i, my - (my - y) * i / (n2 ? n2 : 1), t, t, c);
}
L_NOINLINE static void l_warn_icon(int cx, int y, int h, pixel_t fg, pixel_t bg) {
  for (int r = 0; r < h; r++) {
    int hw = r * (h / 2 + 2) / (h > 1 ? h - 1 : 1);
    l_fill(cx - hw, y + r, hw * 2 + 1, 1, fg);
  }
  l_fill(cx - 1, y + h / 3, 2, h / 3 + 1, bg);
  l_fill(cx - 1, y + h - 4, 2, 2, bg);
}
L_NOINLINE static void l_info_icon(int x, int y, pixel_t c) {
  l_frame(x, y, 16, 16, 1, c);
  l_fill(x + 7, y + 3, 2, 2, c);
  l_fill(x + 7, y + 7, 2, 6, c);
}
static void l_bs_icon(int cx, int cy, pixel_t c) {
  l_tri_left(cx - 5, cy, 7, c);
  l_fill(cx - 1, cy - 3, 12, 7, c);
}
#ifdef DT_LITE_SMITH
// Data-driven two-tone 14x14 geometric vector icons (~260 B total for all 19 icons!)
#define IR(x, y, w, h) (uint8_t)(((x) << 4) | (y)), (uint8_t)(((w) << 4) | (h))
#define IC_FG   0xFC
#define IC_GOOD 0xFD
#define IC_ACC  0xFE
#define IC_END  0xFF
static const uint8_t l_icons[] = {
  // 0: Antenna dipole + RF mast
  IR(7,6,2,9), IR(4,4,3,2), IR(9,4,3,2), IR(4,14,8,2), IC_ACC, IR(2,2,3,2), IR(11,2,3,2), IC_END,
  // 1: Tune crosshair reticle
  IR(2,2,12,1), IR(2,13,12,1), IR(2,2,1,12), IR(13,2,1,12), IC_ACC, IR(0,8,5,1), IR(11,8,5,1), IR(8,0,1,5), IR(8,11,1,5), IR(7,7,3,3), IC_END,
  // 2: SWR dip curve
  IR(1,13,14,1), IR(1,2,1,12), IC_ACC, IR(3,4,3,2), IR(6,8,2,3), IR(8,10,3,2), IR(11,7,2,3), IR(13,4,2,3), IC_END,
  // 3: Smith circular chart
  IR(2,2,13,1), IR(2,14,13,1), IR(2,2,1,13), IR(14,2,1,13), IR(3,8,11,1), IC_ACC, IR(6,5,7,1), IR(6,11,7,1), IR(6,5,1,7), IR(12,5,1,7), IR(8,7,3,3), IC_END,
  // 4: R + jX dual trace
  IR(1,8,14,1), IC_ACC, IR(2,3,4,2), IR(6,5,4,2), IR(10,3,4,2), IC_GOOD, IR(2,11,4,2), IR(6,9,4,2), IR(10,12,4,2), IC_END,
  // 5: Multi-band spectrum scan bars
  IR(1,10,2,5), IR(10,8,2,7), IC_ACC, IR(4,6,2,9), IR(7,2,2,13), IR(13,4,2,11), IC_END,
  // 6: Coax cable + SMA connector
  IR(6,6,8,4), IC_ACC, IR(1,4,5,1), IR(1,11,5,1), IR(1,4,1,8), IR(5,4,1,8), IR(13,3,2,10), IC_END,
  // 7: RF Lab oscilloscope pulse
  IR(1,2,14,1), IR(1,13,14,1), IR(1,2,1,12), IR(14,2,1,12), IC_ACC, IR(3,9,3,1), IR(6,5,2,5), IR(8,5,2,7), IR(10,9,3,1), IC_END,
  // 8: Calibrate target + check
  IR(2,2,13,1), IR(2,14,13,1), IR(2,2,1,13), IR(14,2,1,13), IC_ACC, IR(4,8,2,3), IR(6,10,2,2), IR(8,8,2,2), IR(10,6,2,2), IC_END,
  // 9: Settings 3 sliders
  IR(1,3,14,2), IR(1,8,14,2), IR(1,13,14,2), IC_ACC, IR(4,2,3,4), IR(10,7,3,4), IR(6,12,3,4), IC_END,
  // 10: Ant Designer (PVC Yagi boom + Ref + accented DE + 2 Directors)
  IR(1,7,14,2), IR(2,1,2,14), IR(10,3,2,10), IR(13,4,2,8), IC_ACC, IR(6,2,2,12), IC_END,
  // 11: LogMag S11 dB
  IR(1,2,14,1), IC_ACC, IR(2,4,4,2), IR(6,7,3,6), IR(9,11,3,2), IR(12,6,3,4), IC_END,
  // 12: S21 Through P1 -> P2
  IR(1,4,3,8), IR(12,4,3,8), IC_ACC, IR(4,7,6,2), IR(9,5,2,6), IR(11,7,1,2), IC_END,
  // 13: Choke Check (Ferrite toroid + windings)
  IR(3,3,10,2), IR(3,11,10,2), IR(3,3,2,10), IR(11,3,2,10), IC_ACC, IR(1,7,2,2), IR(13,7,2,2), IR(6,2,2,3), IR(8,11,2,3), IC_END,
  // 14: Custom sweep [f]
  IR(6,7,4,2), IC_ACC, IR(1,2,2,12), IR(1,2,4,2), IR(1,12,4,2), IR(13,2,2,12), IR(11,2,4,2), IR(11,12,4,2), IC_END,
  // 15: L-Match network
  IR(5,3,6,6), IR(8,13,6,2), IC_ACC, IR(1,5,14,2), IR(10,6,2,8), IC_END,
  // 16: CW Signal Gen square wave
  IC_ACC, IR(1,10,3,2), IR(3,4,2,8), IR(3,4,5,2), IR(7,4,2,8), IR(7,10,5,2), IR(11,4,2,8), IR(11,4,4,2), IC_END,
  // 17: LCR capacitor/coil plates
  IR(1,7,5,2), IR(10,7,5,2), IC_ACC, IR(5,2,2,12), IR(9,2,2,12), IC_END,
  // 18: TDR fault reflection spike
  IR(1,12,14,2), IR(3,6,2,6), IC_ACC, IR(9,2,3,10), IC_END,
  // 19: Quartz Crystal symbol
  IR(1,7,3,2), IR(12,7,3,2), IR(4,3,1,10), IR(11,3,1,10), IC_ACC, IR(6,2,4,1), IR(6,13,4,1), IR(6,2,1,12), IR(9,2,1,12), IC_END,
  // 20: Coax Z0 open/short probes
  IR(2,2,12,1), IR(2,13,12,1), IR(2,2,1,12), IR(13,2,1,12), IC_ACC, IR(5,5,6,2), IR(5,9,6,2), IC_END,
};
L_NOINLINE static void l_app_icon(int id, int cx, int cy, pixel_t fg, pixel_t acc) {
  const uint8_t *p = l_icons;
  for (int k = 0; k < id; k++) { while (*p != IC_END) p += (*p >= IC_FG ? 1 : 2); p++; }
  pixel_t c = fg;
  while (*p != IC_END) {
    uint8_t b = *p++;
    if (b >= IC_FG) { c = b == IC_ACC ? acc : b == IC_GOOD ? (fg == T->on_accent ? acc : T->good) : fg; continue; }
    uint8_t s = *p++;
    l_fill(cx - 8 + (b >> 4), cy - 8 + (b & 15), s >> 4, s & 15, c);
  }
}
#endif

static const dt_glyph_t *l_glyph(const dt_font_t *f, uint8_t ch) {
  if (ch < f->first || ch > f->last) return NULL;
  return &f->g[ch - f->first];
}
// The rows a font's printable characters use: y in l_text is the top of these,
// so a size keeps about the height the stock font had (12, 20, 50 px)
typedef struct { int8_t top, h; } l_box_t;
static l_box_t l_font_box(const dt_font_t *f) {
  static const dt_font_t *cf[3];                 // worked out once per font
  static l_box_t cb[3];
  for (int i = 0; i < 3; i++) if (cf[i] == f) return cb[i];
  int top = 127, bot = -127;
  for (int ch = 0x21; ch <= 0x7e && ch <= f->last; ch++) {
    const dt_glyph_t *g = l_glyph(f, ch);
    if (!g || !g->w) continue;
    if (g->yo < top) top = g->yo;
    if (g->yo + g->h > bot) bot = g->yo + g->h;
  }
  l_box_t r = {(int8_t)top, (int8_t)(bot - top)};
  for (int i = 0; i < 3; i++) if (!cf[i]) { cf[i] = f; cb[i] = r; break; }
  return r;
}
// A string ends at '\0' or '\n' (l_lines draws one line per '\n')
#define L_END(c) ((c) == 0 || (c) == '\n')
static const dt_font_t *l_font(int size, const char *s) __attribute__((unused));
static const dt_font_t *l_font(int size, const char *s) {
  if (size < 2) return &dt_font_smallb;
#ifdef DT_LITE_SMITH
  (void)s;
  return &dt_font_big;                           // size >= 5 renders dt_font_big at crisp 2x scale
#else
  if (size < 5) return &dt_font_big;
  for (const char *p = s; !L_END(*p); p++) {     // huge has digits, '.', '-', H, I only
    const dt_glyph_t *g = l_glyph(&dt_font_huge, (uint8_t)*p);
    if (*p != ' ' && (!g || !g->w)) return &dt_font_big;
  }
  return &dt_font_huge;
#endif
}
static int l_font_h(int size) {
#ifdef DT_LITE_SMITH
  int h = l_font_box(size < 2 ? &dt_font_smallb : &dt_font_big).h;
  return size >= 5 ? h * 2 : h;
#else
  static int8_t h[3];
  int i = size < 2 ? 0 : size < 5 ? 1 : 2;
  if (!h[i]) h[i] = l_font_box(i == 0 ? &dt_font_smallb : i == 1 ? &dt_font_big : &dt_font_huge).h;
  return h[i];
#endif
}
static int l_width_f(const dt_font_t *f, const char *s) {
  int w = 0;
#ifdef DT_LITE_SMITH
  const dt_glyph_t *last = NULL;
  for (; !L_END(*s); s++) {
    const dt_glyph_t *g = l_glyph(f, (uint8_t)*s);
    if (g) { w += g->adv; last = g; }
  }
  if (last && last->w > last->adv) w += last->w - last->adv;
#else
  for (; !L_END(*s); s++) { const dt_glyph_t *g = l_glyph(f, (uint8_t)*s); if (g) w += g->adv; }
#endif
  return w;
}
#ifndef L_COUNT
#define L_COUNT(n) do {} while (0)          // the simulator counts decoded pixels here
#endif
#define L_SWAP(v) ((uint16_t)(((v) >> 8) | ((v) << 8)))
#ifdef DT_LITE_SMITH
// Compact precomputed 16x16 2-bit folded-ribbon "N" logo (direct theme palette, zero blend math!)
L_NOINLINE static void l_ns_logo(int x, int y, int sz) {
  static const uint8_t bmp[64] = {
    0x01,0xfd,0x00,0x7d,0x01,0xff,0x01,0xff,0x03,0xff,0x43,0xff,0x07,0xfe,0x87,0xff,
    0x07,0xfe,0x87,0xfd,0x0f,0xfe,0x9f,0xfd,0x1f,0xfa,0xaf,0xfc,0x1f,0xfa,0xaf,0xf4,
    0x3f,0xfa,0xbf,0xf4,0x7f,0xfa,0xbf,0xf0,0x7f,0xda,0xbf,0xd0,0xff,0xc6,0xff,0xd0,
    0xff,0xc6,0xff,0xc0,0xff,0x41,0xff,0x40,0xff,0x41,0xff,0x40,0x7d,0x00,0x7d,0x00,
  };
  int sc = sz >= 32 ? 2 : 1, d = 16 * sc;
  if (sz > d) { x += (sz - d) / 2; y += (sz - d) / 2; }
  pixel_t c_hi = (T->accent != T->strong) ? T->accent : T->strong;
  pixel_t c_lo = (L_THEME_IDX == 2 || L_THEME_IDX == 4) ? T->strong : T->muted;
  pixel_t pal[4] = { T->bg, T->rule, c_lo, c_hi };
  pixel_t *buf = spi_buffer;
  for (int py = 0; py < d; py++) {
    int sy = sc == 2 ? py >> 1 : py;
    for (int px = 0; px < d; px++) {
      int sx = sc == 2 ? px >> 1 : px;
      *buf++ = pal[(bmp[(sy << 2) | (sx >> 2)] >> (6 - ((sx & 3) << 1))) & 3];
    }
  }
  lcd_bulk(x, y, d, d);
}
// Ultra-compact crisp 1-bit text renderer (1x smallb/big, 2x big for size >= 5 hero numerals)
__attribute__((noinline, used)) int l_text(int x, int y, int align, int size, pixel_t fg, pixel_t bg, const char *s) {
  const dt_font_t *f = size < 2 ? &dt_font_smallb : &dt_font_big;
  int sc = size >= 5 ? 2 : 1;
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, s) * sc, th = bx.h * sc;
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  if (w <= 0 || x >= L_W) return 0;
  if (x < 0) x = 0;
  if (x + w > L_W) w = L_W - x;
  if (w <= 0 || w > SPI_BUFFER_SIZE) return 0;
  int rows = SPI_BUFFER_SIZE / w;
  if (sc == 2 && rows > 1) rows &= ~1;
  for (int r0 = 0; r0 < th; r0 += rows) {
    int rh = th - r0 < rows ? th - r0 : rows;
    pixel_t *buf = spi_buffer;
    for (int i = 0; i < w * rh; i++) buf[i] = bg;
    int gx = 0;
    for (const char *p = s; !L_END(*p); p++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g) continue;
      if (g->w) {
        const uint8_t *d = f->bits + g->off;
        int gw = g->w, oy0 = (g->yo - bx.top) * sc - r0;
        for (int row = 0; row < g->h; row++) {
          int sy = oy0 + row * sc;
          if (sy + sc <= 0 || sy >= rh) continue;
          int pos = row * gw;
          L_COUNT(gw);
          for (int col = 0; col < gw; col++, pos++) {
            if ((d[pos >> 3] >> (7 - (pos & 7))) & 1) {
              int sx = gx + col * sc;
              if ((unsigned)sx < (unsigned)w) {
                if (sc == 1) {
                  buf[sy * w + sx] = fg;
                } else {
                  if ((unsigned)sy < (unsigned)rh) {
                    buf[sy * w + sx] = fg;
                    if (sx + 1 < w) buf[sy * w + sx + 1] = fg;
                  }
                  if ((unsigned)(sy + 1) < (unsigned)rh) {
                    buf[(sy + 1) * w + sx] = fg;
                    if (sx + 1 < w) buf[(sy + 1) * w + sx + 1] = fg;
                  }
                }
              }
            }
          }
        }
      }
      gx += g->adv * sc;
    }
    lcd_bulk(x, y + r0, w, rh);
  }
  return w;
}
#else
#define L_RLE_KEEP 16                         // run-length decoders kept between strips
// Text at x (align: 0 left, 1 centre, 2 right), y = top of the letters
DT_HOT static int l_text(int x, int y, int align, int size, pixel_t fg, pixel_t bg, const char *s) {
  const dt_font_t *f = l_font(size, s);
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
  if (w <= 0) return 0;
  if (x < 0) x = 0;
  if (x >= L_W) return 0;
  if (x + w > L_W) w = L_W - x;
  if (w <= 0 || w > SPI_BUFFER_SIZE) return 0;
  // 16 shades from the background to the text colour (kept for the last pair:
  // most text on a screen shares its colours)
  static pixel_t ramp[16], r_fg = 1, r_bg = 1;
  if (fg != r_fg || bg != r_bg) {
    uint16_t F = L_SWAP(fg), B = L_SWAP(bg);
    for (int a = 0; a < 16; a++) {
      int r = ((F >> 11) * a + (B >> 11) * (15 - a) + 7) / 15;
      int g = (((F >> 5) & 63) * a + ((B >> 5) & 63) * (15 - a) + 7) / 15;
      int b = ((F & 31) * a + (B & 31) * (15 - a) + 7) / 15;
      ramp[a] = L_SWAP((uint16_t)(r << 11 | g << 5 | b));
    }
    r_fg = fg; r_bg = bg;
  }
  // Run-length fonts can't jump to a row: each character's decoder (byte,
  // pixel) carries on from where the last strip stopped
  uint16_t rle_i[L_RLE_KEEP], rle_pos[L_RLE_KEEP];
  if (f->rle == 1) for (int k = 0; k < L_RLE_KEEP; k++) rle_i[k] = rle_pos[k] = 0;
  int rows = SPI_BUFFER_SIZE / w;
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    pixel_t *buf = spi_buffer;
    for (int i = 0; i < w * rh; i++) buf[i] = bg;
    int gx = 0, k = 0;
    for (const char *p = s; !L_END(*p); p++, k++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g) continue;
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (g->w && gr0 < gr1) {
        const uint8_t *d = f->bits + g->off;
        int ox = gx + g->xo, oy = g->yo - bx.top - r0, gw = g->w;
        if (!f->rle) {
          for (int row = gr0; row < gr1; row++) {
            if ((unsigned)(oy + row) >= (unsigned)rh) continue;
            pixel_t *line = buf + (oy + row) * w + ox;
            int pos = row * gw;
            L_COUNT(gw);
            for (int col = 0; col < gw; col++, pos++) {
              int a = (pos & 1) ? (d[pos >> 1] & 15) : (d[pos >> 1] >> 4);
              if (a && (unsigned)(ox + col) < (unsigned)w) line[col] = ramp[a];
            }
          }
        } else {
          bool keep = k < L_RLE_KEEP;
          int i = keep ? rle_i[k] : 0, pos = keep ? rle_pos[k] : 0, end = gr1 * gw;
          int row = pos / gw, col = pos - row * gw, si = -1, sp = 0;
          pixel_t *line = buf + (oy + row) * w + ox;
          while (pos < end) {
            uint8_t v = d[i];
            int a = v >> 4, n = (v & 15) + 1;
            if (pos + n > end) { si = i; sp = pos; }
            i++; pos += n;
            L_COUNT(n);
            while (n--) {
              if (a && row >= gr0 && (unsigned)(ox + col) < (unsigned)w && (unsigned)(oy + row) < (unsigned)rh)
                line[col] = ramp[a];
              if (++col == gw) { col = 0; row++; line += w; }
            }
          }
          if (keep) { rle_i[k] = si >= 0 ? si : i; rle_pos[k] = si >= 0 ? sp : pos; }
        }
      }
      gx += g->adv;
    }
    lcd_bulk(x, y + r0, w, rh);
  }
  return w;
}
#endif
#if defined(DT_LITE_SMITH) && defined(UI_BOX_W)
static void dtl_stock_str(int x, int y, const char *s) {
  for (; *s; y += 13) {
    l_text(x, y, 0, 1, foreground_color, background_color, s);
    while (*s && *s != '\n') s++;
    if (*s == '\n') s++;
  }
}
#endif
// Compact 4-register-argument drawing helpers (zero stack pushes on Cortex-M0)
L_NOINLINE static void l_bg(int x, int y, int w, int h) { l_fill(x, y, w, h, T->bg); }
L_NOINLINE static void l_fp(int x, int y, int w, int h) { l_fill(x, y, w, h, T->panel); }
L_NOINLINE static void l_fa(int x, int y, int w, int h) { l_fill(x, y, w, h, T->accent); }
L_NOINLINE static void l_clr(void) { l_bg(0, L_BAR_H, L_W, L_KEYS_Y - L_BAR_H); }
L_NOINLINE static int  l_t1(int x, int y, pixel_t fg, const char *s)  { return l_text(x, y, 0, 1, fg, T->bg, s); }
L_NOINLINE static void l_t2(int x, int y, pixel_t fg, const char *s)  { l_text(x, y, 0, 2, fg, T->bg, s); }
L_NOINLINE static void l_tr1(int x, int y, pixel_t fg, const char *s) { l_text(x, y, 2, 1, fg, T->bg, s); }
L_NOINLINE static void l_tc1(int x, int y, pixel_t fg, const char *s) { l_text(x, y, 1, 1, fg, T->bg, s); }
L_NOINLINE static void l_tp1(int x, int y, pixel_t fg, const char *s) { l_text(x, y, 0, 1, fg, T->panel, s); }
L_NOINLINE static void l_tp2(int x, int y, pixel_t fg, const char *s) { l_text(x, y, 0, 2, fg, T->panel, s); }
#ifdef DT_LITE_SMITH
L_NOINLINE static void l_tpr1(int x, int y, pixel_t fg, const char *s) { l_text(x, y, 2, 1, fg, T->panel, s); }
#endif
// Lines of small text, one per '\n', each step pixels below the last
L_NOINLINE static void l_lines(int x, int y, pixel_t fg, int step, const char *s) {
  for (;;) {
    l_t1(x, y, fg, s);
    while (!L_END(*s)) s++;
    if (!*s++) return;
    y += step;
  }
}
// True while redrawing after a sweep: the screen is not cleared first, values are
// redrawn in place (text paints its own background), so nothing blinks
static bool l_live;
// Text in a fixed-width field: the text, then the rest of the field cleared,
// so a shorter new value leaves nothing of the old one behind
L_NOINLINE static void l_textf(int x, int y, int align, int size, pixel_t fg, pixel_t bg, int fw, const char *s) {
  int w = l_text(x, y, align, size, fg, bg, s), h = l_font_h(size);
  if (w >= fw) return;
  int x0 = align == 1 ? x - fw / 2 : align == 2 ? x - fw : x;
  int tx = align == 1 ? x - w / 2 : align == 2 ? x - w : x;
  if (tx > x0) l_fill(x0, y, tx - x0, h, bg);
  if (tx + w < x0 + fw) l_fill(tx + w, y, x0 + fw - tx - w, h, bg);
}
#define L_TF(al, sz, fw, pnl) (((uint32_t)(fw) << 7) | ((pnl) ? 64u : 0u) | ((uint32_t)(sz) << 2) | (uint32_t)(al))
L_NOINLINE static void l_tf4(uint32_t xy, uint32_t spec, pixel_t fg, const char *s) {
  l_textf((int)(xy >> 16), (int)(xy & 0xFFFF), (int)(spec & 3), (int)((spec >> 2) & 7),
          fg, (spec & 64) ? T->panel : T->bg, (int)(spec >> 7), s);
}

#ifndef ARG_F
#define ARG_F(x) (x)
#endif

L_NOINLINE static void l_fmt_mhz(char *b, int n, freq_t f) { plot_printf(b, n, "%.3f MHz", ARG_F((float)f / 1e6f)); }
L_NOINLINE static void l_fmt_swr(char *b, int n, float v) {
  if (v > 0 && v < 9.995f) plot_printf(b, n, "%.2f", ARG_F(v)); else strcpy(b, "HI");
}
#ifdef DT_LITE_SMITH
// Auto-scaling impedance formatter so 3- and 4-digit R/X values never overflow Tune / Smith / Check
static void l_fmt_ohm(char *b, int n, float v) {
  float a = v < 0 ? -v : v;
  if (a >= 9995.0f)      plot_printf(b, n, "%.0fk", ARG_F(a / 1000.0f));
  else if (a >= 999.5f)  plot_printf(b, n, "%.1fk", ARG_F(a / 1000.0f));
  else if (a >= 99.95f)  plot_printf(b, n, "%.0f",  ARG_F(a));
  else                   plot_printf(b, n, "%.1f",  ARG_F(a));
}
L_NOINLINE static void l_fmt_z(char *b, int n, const char *pfx, float r, float x) {
  char rb[10], xb[10];
  l_fmt_ohm(rb, sizeof rb, r);
  l_fmt_ohm(xb, sizeof xb, x);
  plot_printf(b, n, "%s%s %s j%s " OHM, pfx, rb, x < 0 ? MINUS : "+", xb);
}
#else
L_NOINLINE static void l_fmt_z(char *b, int n, const char *pfx, float r, float x) {
  plot_printf(b, n, "%s%.1f %s j%.1f " OHM, pfx, ARG_F(r), x < 0 ? MINUS : "+", ARG_F(x < 0 ? -x : x));
}
#endif
L_NOINLINE static void l_fmt_rl(char *b, int n, const char *pfx, float v) {
  if (v > 1.0005f && v < 99.0f) {
    float g = (v - 1.0f) / (v + 1.0f);
    plot_printf(b, n, "%s%.1f dB", pfx, ARG_F(-2.0f * vna_log10f_x_10(g)));
  } else strcpy(b, *pfx ? "" : "-");
}
#ifdef DT_LITE_SMITH
// Forward power % from SWR: 100 * (1 - ((SWR-1)/(SWR+1))^2)
static float l_fwd_pct(float v) {
  if (!(v >= 1.0f && v < 99.0f)) return 0.0f;
  float g = (v - 1.0f) / (v + 1.0f);
  return (1.0f - g * g) * 100.0f;
}
// Convert reactance X (ohms) at frequency f (Hz) into L (nH/uH/mH) or C (pF/nF/uF)
L_NOINLINE static void l_fmt_lc(char *b, int n, freq_t f, float x) {
  if (!f || vna_isinff(x) || (x > -0.5f && x < 0.5f)) { strcpy(b, "X ~ 0"); return; }
  float w = 6.2831853f * (float)f;
  if (x > 0.0f) {
    float lh = x / w;
    if (lh < 1e-6f)      plot_printf(b, n, "L %.1f nH", ARG_F(lh * 1e9f));
    else if (lh < 1e-3f) plot_printf(b, n, "L %.2f uH", ARG_F(lh * 1e6f));
    else                 plot_printf(b, n, "L %.2f mH", ARG_F(lh * 1e3f));
  } else {
    float cf = 1.0f / (w * (-x));
    if (cf < 1e-9f)      plot_printf(b, n, "C %.1f pF", ARG_F(cf * 1e12f));
    else if (cf < 1e-6f) plot_printf(b, n, "C %.2f nF", ARG_F(cf * 1e9f));
    else                 plot_printf(b, n, "C %.2f uF", ARG_F(cf * 1e6f));
  }
}
// Format 2:1 SWR bandwidth from L.res.bw_lo / bw_hi
L_NOINLINE static void l_fmt_bw(char *b, int n, const dt_result_t *r) {
  if (!(r->flags & 0x04) || r->bw_hi <= r->bw_lo) { strcpy(b, "-"); return; }
  freq_t bw = r->bw_hi - r->bw_lo;
  bool clipped = (r->flags & 0x18) != 0;
  if (bw >= 1000000) plot_printf(b, n, "%s%.2f MHz", clipped ? ">" : "", ARG_F(bw / 1e6f));
  else               plot_printf(b, n, "%s%u kHz",   clipped ? ">" : "", (unsigned)(bw / 1000));
}
// Return 10^(-db100 / 1000) * 100 (% power kept) without pulling powf from libm
static int l_db_kept_pct(int db100) {
  static const uint16_t tbl[11] = {1000, 794, 631, 501, 398, 316, 251, 200, 158, 126, 100};
  if (db100 <= 0) return 100;
  int tens = db100 / 1000;
  if (tens >= 3) return 0;
  int rem = db100 % 1000, idx = rem / 100, frac = rem % 100;
  int v = tbl[idx] - (tbl[idx] - tbl[idx + 1]) * frac / 100;
  while (tens--) v = (v + 5) / 10;
  return (v + 5) / 10;
}
// S11 return loss (LogMag dB <= 0) at sweep index i
static float l_s11_db(int i) {
  float gr, gi, r, x;
  dt_point(i, &gr, &gi, &r, &x);
  float m2 = gr * gr + gi * gi;
  if (m2 < 1e-6f) return -60.0f;
  float db = vna_log10f_x_10(m2);   // 10 * log10(|G|^2) = 20 * log10(|G|)
  return db > 0.0f ? 0.0f : db < -60.0f ? -60.0f : db;
}
// Raw S21 magnitude in dB from PORT 2 (measured[1])
static float l_s21_raw_db(int i) {
  if (i < 0) i = 0;
  if (i >= sweep_points) i = sweep_points - 1;
  float re = measured[1][i][0], im = measured[1][i][1];
  float m2 = re * re + im * im;
  if (m2 < 1e-8f) return -80.0f;
  float db = vna_log10f_x_10(m2);
  return db > 10.0f ? 10.0f : db < -80.0f ? -80.0f : db;
}
static bool l_s21_ref_valid(void) {
  return l_s21_ok && l_s21_f0 == frequency0 && l_s21_f1 == frequency1 && l_s21_ok == (uint8_t)sweep_points;
}
static float l_s21_db(int i) {
  float db = l_s21_raw_db(i);
  if (l_s21_ref_valid()) db -= l_s21_ref[i] * 0.01f;
  return db > 10.0f ? 10.0f : db < -80.0f ? -80.0f : db;
}
static float l_s21_phase_deg(int i) {
  if (i < 0) i = 0;
  if (i >= sweep_points) i = sweep_points - 1;
  float deg = vna_atan2f_deg(measured[1][i][1], measured[1][i][0]);
  if (l_s21_ref_valid()) {
    deg -= l_s21_pref[i] * 0.01f;
    while (deg >  180.0f) deg -= 360.0f;
    while (deg < -180.0f) deg += 360.0f;
  }
  return deg;
}
// S11 title-bar right badge: shows "75Ω" (or "<band> 75Ω") whenever 75 ohm Port Z is active
L_NOINLINE static const char *l_s11_right(const char *base) {
  if (!(L_CFG_FLAGS & DT_FLAG_Z75)) return base;
  static char zb[16];
  if (!base || !*base) return "75" OHM;
  if (strlen(base) > 6) return "75" OHM;
  plot_printf(zb, sizeof zb, "%s 75" OHM, base);
  return zb;
}
// Find up to max_n resonance crossings (Im(Gamma) == 0; handles both series X=0 & parallel B=0 poles cleanly!)
// When idx0 != NULL (LCR SRF mode): uses 0 deadband & stores nearest sweep index of first crossing in *idx0.
L_NOINLINE static int l_res_scan(float *rx, freq_t *rf, int max_n, int *idx0) {
  int n = sweep_points, cnt = 0, sgn = 0;
  float db = idx0 ? 0.0f : 0.02f;
  if (!L.have || n < 3) return 0;
  float pgr = 0, pgi = 0;
  for (int i = 0; i < n && cnt < max_n; i++) {
    float gr, gi, r, x;
    dt_point(i, &gr, &gi, &r, &x);
    int s = gi > db ? 1 : gi < -db ? -1 : 0;
    if (s && sgn && s != sgn && i > 0) {
      float den = pgi - gi;
      float t = (den > 1e-6f || den < -1e-6f) ? pgi / den : 0.5f;
      if (t < 0.0f) t = 0.0f;
      if (t > 1.0f) t = 1.0f;
      if (rx) rx[cnt] = pgr + (gr - pgr) * t;
      if (rf) {
        freq_t f0 = getFrequency(i - 1), f1 = getFrequency(i);
        rf[cnt] = f0 + (freq_t)((float)(f1 - f0) * t);
      }
      if (idx0 && cnt == 0) *idx0 = t < 0.5f ? i - 1 : i;
      cnt++;
    }
    if (s) sgn = s;
    pgr = gr; pgi = gi;
  }
  return cnt;
}
static inline int l_res_find(float *rx, freq_t *rf, int max_n) { return l_res_scan(rx, rf, max_n, NULL); }
static inline int l_lcr_find_srf(freq_t *f_srf) {
  int idx = -1;
  if (f_srf) *f_srf = 0;
  l_res_scan(NULL, f_srf, 1, &idx);
  return idx;
}
// Linear-interpolated S21 peak, -3 dB bandwidth (Hz), and Q = f_pk / BW (shared by S21 & Xtal)
// Also optionally outputs -3 dB low/high edge frequencies & notch minimum for auto filter detection.
static freq_t l_s21_fc_lo, l_s21_fc_hi;
static int16_t l_s21_min_i;
static float   l_s21_min_db;
L_NOINLINE static void l_s21_bw_q(int *pk_i, float *pk_db, float *bw_hz, float *q_val) {
  int n = sweep_points, pi = 0, mi = 0;
  float pv = -999.0f, mv = 999.0f;
  for (int i = 0; i < n; i++) {
    float v = l_s21_db(i);
    if (v > pv) { pv = v; pi = i; }
    if (v < mv) { mv = v; mi = i; }
  }
  *pk_i = pi; *pk_db = pv; *bw_hz = 0.0f; *q_val = 0.0f;
  l_s21_fc_lo = l_s21_fc_hi = 0;
  l_s21_min_i = (int16_t)mi; l_s21_min_db = mv;
  if (n < 3 || frequency1 <= frequency0 || pv < -45.0f) return;
  float thr = pv - 3.0f, il = -1.0f, ih = -1.0f;
  float df = (float)(frequency1 - frequency0) / (float)(n - 1);
  for (int i = pi; i > 0; i--) {
    float a = l_s21_db(i), b = l_s21_db(i - 1);
    if (b <= thr && a > b) { il = (float)i - (a - thr) / (a - b); break; }
  }
  for (int i = pi; i < n - 1; i++) {
    float a = l_s21_db(i), b = l_s21_db(i + 1);
    if (b <= thr && a > b) { ih = (float)i + (a - thr) / (a - b); break; }
  }
  if (il >= 0.0f) l_s21_fc_lo = frequency0 + (freq_t)(il * df);
  if (ih >= 0.0f) l_s21_fc_hi = frequency0 + (freq_t)(ih * df);
  if (il >= 0.0f && ih > il) {
    *bw_hz = (ih - il) * df;
    if (*bw_hz > 1.0f) *q_val = (float)getFrequency(pi) / *bw_hz;
  }
}
// Jump marker to lowest SWR dip (or peak S21 transmission)
L_NOINLINE static void l_jump_min(void) {
  int n = sweep_points, best = 0;
  if (!L.have || n < 2) return;
  if (L.view == LV_S21 || L.view == LV_CHOKE) {
    float bv = L.view == LV_CHOKE ? 999.0f : -999.0f;
    for (int i = 0; i < n; i++) {
      float v = l_s21_db(i);
      if (L.view == LV_CHOKE ? (v < bv) : (v > bv)) { bv = v; best = i; }
    }
  } else {
    float bv = 1e9f;
    for (int i = 0; i < n; i++) { float v = dt_swr_point(i); if (v < bv) { bv = v; best = i; } }
  }
  L.marker = best;
  L.live = true;
}
static bool l_ghost_ok_k(uint8_t kind) {
  return l_ghost_n && l_ghost_kind == kind && l_ghost_n == (uint8_t)sweep_points && l_ghost_f0 == frequency0 && l_ghost_f1 == frequency1;
}
L_NOINLINE static void l_fmt_df(char *b, int n, int32_t df) {
  if (df >= 1000000 || df <= -1000000) plot_printf(b, n, "dF %+.2fM", ARG_F((float)df / 1e6f));
  else                                 plot_printf(b, n, "dF %+dk", (int)(df / 1000));
}
static uint8_t l_ghost_q(float v) {
  if (!(v < 4.0f)) v = 4.0f;
  if (v < 1.0f) v = 1.0f;
  return (uint8_t)(1 + (int)((v - 1.0f) / 3.0f * 254.0f));
}
static uint8_t l_ghost_q_db(float db) {
  if (db > 0.0f) db = 0.0f;
  if (db < -60.0f) db = -60.0f;
  return (uint8_t)(1 + (int)((db + 60.0f) / 60.0f * 254.0f));
}
static void l_ghost_update_env(void) {
  if (!L.ghost_env) return;
  if (L.view == LV_S21 && l_ghost_ok_k(1)) {
    for (int i = 0; i < l_ghost_n; i++) {
      uint8_t q = l_ghost_q_db(l_s21_db(i));
      if (q > l_ghost[i]) l_ghost[i] = q;          // S21 Peak-Hold Max Envelope!
    }
  } else if (l_ghost_ok_k(0)) {
    for (int i = 0; i < l_ghost_n; i++) {
      uint8_t q = l_ghost_q(dt_swr_point(i));
      if (q < l_ghost[i]) l_ghost[i] = q;          // SWR Min-Dip Envelope!
    }
  }
}
L_NOINLINE static void l_ghost_toggle(void) {
  uint8_t kind = L.view == LV_S21 ? 1 : 0;
  if (l_ghost_ok_k(kind)) {
    if (!L.ghost_env) { L.ghost_env = 1; L.dirty = true; return; }
    l_ghost_n = 0; L.ghost_env = 0; L.dirty = true; return;
  }
  if (!L.have || sweep_points < 2) return;
  int n = sweep_points;
  for (int i = 0; i < n; i++) l_ghost[i] = kind ? l_ghost_q_db(l_s21_db(i)) : l_ghost_q(dt_swr_point(i));
  l_ghost_f0 = frequency0; l_ghost_f1 = frequency1; l_ghost_n = (uint8_t)n; l_ghost_kind = kind; L.ghost_env = 0;
  L.dirty = true;
}
L_NOINLINE static void l_delta_toggle(void) {
  if (!L.have) return;
  L.mk_ref = (L.mk_ref >= 0) ? -1 : L.marker;
  L.dirty = true;
}
// Compact tappable footer keycap pill (Flipper hardware style)
L_NOINLINE static void l_pill(int x, int y, int w, int h, const char *s, bool active) {
  pixel_t bg = active ? T->accent : T->bg;
  pixel_t fg = active ? T->on_accent : T->strong;
  l_card(x, y, w, h, active ? 6 : 0);
  l_text(x + w / 2, y + (h - l_font_h(1)) / 2, 1, 1, fg, bg, s);
}
#endif

// Calibration PORT 1 big arrow + PORT 2 SMA connector diagram (H4 style, top 64 px)
static void l_port_arrow(void) {
  l_bg(0, 0, L_W, 64);
  // PORT 2 SMA connector silhouette (top left)
  l_fill(36, 0, 14, 7, T->border);
  l_fill(39, 7, 8, 4, T->border);
  l_tc1(43, 16, T->muted, "PORT 2");
  l_tc1(43, 29, T->muted, "not used");
  // PORT 1 big upward arrow pointing at top-right SMA port
  for (int r = 0; r <= 22; r++) {
    int hw = r * 18 / 22;
    l_fa(210 - hw, 2 + r, hw * 2 + 1, 1);
  }
  l_fa(202, 24, 16, 35);
  l_text(186, 18, 2, 2, T->accent_text, T->bg, "PORT 1");
  l_tr1(186, 40, T->muted, "S11 " MDOT " top right");
}

// Battery, at the right end of the status bar: percent from the cell voltage, on the
// same scale as the H4 build (3.2 V = 0 %, 4.1 V = 100 %), white on red at 10 % or
// less. Nothing is drawn on boards that cannot measure it (older NanoVNA-H boards
// without diode D2: adc_vbat_read() gives -1). The reading is cached for 5 s.
static int16_t l_bat_pct = -1;               // percent in the title bar now (-1: none)
static int     l_bat_w;                      // width kept for it (0: none)
static void l_battery(void) {
  int v = adc_vbat_read(), p = -1;
  if (v > 0) { p = (v - 3200) * 100 / 900; if (p < 0) p = 0; if (p > 100) p = 100; }
  if (l_live && p == l_bat_pct) return;      // after a sweep: redraw only when it changed
  l_bat_pct = p;
  l_bat_w = p < 0 ? 0 : l_width_f(&dt_font_smallb, "100%");
  if (p < 0) return;
  char b[6];
  plot_printf(b, sizeof b, "%d%c", p, '%');
  bool low = p <= 10;
#ifdef DT_LITE_SMITH
  // Crisp monochrome Flipper pixel-art battery shell (4 discrete charge bars) + percentage
  int total_w = l_bat_w + 22;
  int cx = L_W - total_w - 3;
  pixel_t bg = low ? L_BAT_LOW_BG : T->bg;
  pixel_t fg = low ? L_BAT_LOW_FG : T->strong;
  l_fill(cx, 0, total_w + 3, L_BAR_H - 1, bg);
  int bx = cx + 2, by = 5;
  pixel_t rim = low ? L_BAT_LOW_FG : T->strong;
  l_frame(bx, by, 14, 9, 1, rim);
  l_fill(bx + 14, by + 2, 2, 5, rim);
  int bars = (p + 12) / 25;
  if (p > 0 && bars < 1) bars = 1;
  if (bars > 4) bars = 4;
  for (int i = 0; i < bars; i++) l_fill(bx + 2 + i * 2 + (i > 1 ? 1 : 0), by + 2, 2, 5, rim);
  l_textf(L_W - 4, 4, 2, 1, fg, bg, l_bat_w, b);
#else
  int cell_w = l_bat_w + 8;
  int cx = L_W - cell_w;
  pixel_t bg = low ? L_BAT_LOW_BG : T->bg;
  pixel_t fg = low ? L_BAT_LOW_FG : T->text;
  l_fill(cx - 1, 0, 1, L_BAR_H - 1, T->border);
  l_fill(cx, 0, cell_w, L_BAR_H - 1, bg);
  l_textf(L_W - 4, 5, 2, 1, fg, bg, l_bat_w, b);
#endif
}

// Status bar (NorthernStudios V2 elevated telemetry header on SMITH=1; H4 bar on standard Lite)
L_NOINLINE static void l_title_c(const char *t, const char *right, pixel_t rc) {
  if (!l_live) {
#ifdef DT_LITE_SMITH
    // Ultra-clean Flipper / Braun top status bar: open bg, folded-ribbon N logo, crisp ink rule
    l_bg(0, 0, L_W, L_BAR_H - 1);
    l_hline(L_BAR_H - 1, T->border);
    l_ns_logo(4, 2, 16);
    l_text(24, 4, 0, 1, T->strong, T->bg, t);
#else
    l_bg(0, 0, L_W, L_BAR_H - 1);
    l_fa(0, 0, 24, L_BAR_H - 1);
    l_text(12, 5, 1, 1, T->on_accent, T->accent, "DT");
    int tw = l_t1(28, 5, T->accent_text, t);
    l_fill(28 + tw + 5, 0, 1, L_BAR_H - 1, T->border);
    l_hline(L_BAR_H - 1, T->border);
#endif
  }
  l_battery();
  if (!l_live && right) {
#ifdef DT_LITE_SMITH
    int r = L_W - (l_bat_w ? l_bat_w + 27 : 6);
    int rw = l_width_f(&dt_font_smallb, right);
    if (r - rw > 104) l_text(r, 4, 2, 1, rc, T->bg, right);
#else
    int r = L_W - (l_bat_w ? l_bat_w + 9 : 0);
    int rw = l_width_f(&dt_font_smallb, right);
    int rx = r - rw - 8;
    l_fill(rx - 1, 0, 1, L_BAR_H - 1, T->border);
    l_tr1(r - 4, 5, rc, right);
#endif
  }
}
L_NOINLINE static void l_title(const char *t, const char *right) { l_title_c(t, right, T->text); }
L_NOINLINE static void l_title0(const char *t) { l_title_c(t, NULL, T->text); }

#ifndef L_KEYS_HOOK
#define L_KEYS_HOOK(k) do {} while (0)      // the simulator notes the key labels here
#endif
// Soft keys (NorthernStudios V2 recessed chamfered command dock on SMITH=1; H4 bar on standard)
L_NOINLINE static void l_keys5(const char *a, const char *b, const char *c, const char *d, bool main) {
  const char *k[4] = {a, b, c, d};
  L_KEYS_HOOK(k);
  if (l_live) return;
  int w = L_W / 4;
#ifdef DT_LITE_SMITH
  // Flipper-style physical keycap dock: open canvas + 2px ink rule + hard-shadow tactile buttons
  l_fill(0, L_KEYS_Y, L_W, 2, T->border);
  l_bg(0, L_KEYS_Y + 2, L_W, L_KEYS_H - 2);
  for (int i = 0; i < 4; i++) {
    if (!k[i]) continue;
    bool acc = main && i == 3;
    int bx = i * w + 1, by = L_KEYS_Y + 6, bw = w - 3, bh = L_KEYS_H - 11;
    pixel_t bg = acc ? T->accent : T->bg;
    pixel_t fg = acc ? T->on_accent : T->strong;
    l_card(bx, by, bw, bh, acc ? 3 : 0);
    if (k[i][0] == L_KEY_DOWN[0])    l_tri_down(bx + bw / 2, by + bh / 2, 6, fg);
    else if (k[i][0] == L_KEY_UP[0]) l_tri_up(bx + bw / 2, by + bh / 2, 6, fg);
    else if (i == 0 && (!strcmp(k[i], "BACK") || !strcmp(k[i], "MENU"))) {
      l_tri_left(bx + 8, by + bh / 2, 4, fg);
      l_text(bx + bw / 2 + 4, by + (bh - l_font_h(1)) / 2, 1, 1, fg, bg, k[i]);
    } else {
      l_text(bx + bw / 2, by + (bh - l_font_h(1)) / 2, 1, 1, fg, bg, k[i]);
    }
  }
#else
  l_hline(L_KEYS_Y, T->accent);
  l_bg(0, L_KEYS_Y + 1, L_W, L_KEYS_H - 1);
  for (int i = 0; i < 4; i++) {
    if (!k[i]) continue;
    bool acc = main && i == 3;
    int bx = i * w + 2, by = L_KEYS_Y + 4, bw = w - 4, bh = L_KEYS_H - 7;
    pixel_t bg = acc ? T->accent : T->panel;
    pixel_t fg = acc ? T->on_accent : T->accent_text;
    l_fill(bx, by, bw, bh, bg);
    if (!acc) l_fr1(bx, by, bw, bh);
    if (k[i][0] == L_KEY_DOWN[0])    l_tri_down(bx + bw / 2, by + bh / 2, 7, fg);
    else if (k[i][0] == L_KEY_UP[0]) l_tri_up(bx + bw / 2, by + bh / 2, 7, fg);
    else l_text(bx + bw / 2, by + (bh - l_font_h(1)) / 2, 1, 1, fg, bg, k[i]);
  }
#endif
}
L_NOINLINE static void l_keys_m(const char *b, const char *c, const char *d) { l_keys5("MENU", b, c, d, true); }
#define l_keys(a, b, c, d)       l_keys5(a, b, c, d, true)
#define l_keys_plain(a, b, c, d) l_keys5(a, b, c, d, false)

// "Measuring..." where the soft keys are, while a blocking sweep runs
static void l_busy(void) {
  T = &l_themes[L_THEME_IDX];
  l_hline(L_KEYS_Y, T->accent);
  l_bg(0, L_KEYS_Y + 1, L_W, L_KEYS_H - 1);
  l_tc1(L_W / 2, L_KEYS_Y + 14, T->accent_text, "Measuring...");
}

static bool l_cal_ok(void) { return (cal_status & CALSTAT_APPLY) != 0; }
static bool l_any_cal(void) { return dt_any_cal_slot() >= 0; }

#ifndef DT_LITE_SMITH
static int l_stars(float swr) {
  if (!(swr < 3.005f)) return 0;
  return swr < 1.205f ? 5 : swr < 1.505f ? 4 : swr < 2.005f ? 3 : swr < 2.505f ? 2 : 1;
}
// Five rating squares on a given background (gold on DAY white theme, yellow on dark themes)
L_NOINLINE static void l_draw_stars_bg(int x, int y, int n, pixel_t bg) {
  pixel_t off = T->border;
  for (int i = 0; i < 5; i++) {
    l_fill(x + i * 14, y, 10, 10, i < n ? T->star_on : off);
    if (i < 4) l_fill(x + i * 14 + 10, y, 4, 10, bg);
  }
}
#endif

//------------------------------------------------------------------------------
// Bands and sweeps
//------------------------------------------------------------------------------
#ifdef DT_LITE_SMITH
static int l_vis_rows(uint8_t v) {
  return (v == LV_MENU || v == LV_TOOLS) ? L_FROWS : v == LV_BANDS ? L_BAND_ROWS : L_ROWS;
}
#else
static int l_vis_rows(uint8_t v) { (void)v; return L_ROWS; }
#endif
L_NOINLINE static void l_go(uint8_t v, uint8_t sel) {
  // A list opens on the page UP/DOWN would show
  int vr = l_vis_rows(v);
  L.view = v; L.sel = sel; L.top = sel - sel % vr; L.dirty = true; L.about_taps = 0; L.dfu_armed = 0;
#ifdef DT_LITE_SMITH
  if (v != LV_CHART && v != LV_SMITH && v != LV_RX && v != LV_LOGMAG && v != LV_S21 && v != LV_KEYPAD) L.mk_ref = -1;
#endif
}

L_NOINLINE static void l_open_band(int b) {
  dt_enter();
  dt_select_band(b);
  if ((L_CFG_BAND & 0x1F) != b + 1) {
    L_CFG_BAND = (uint8_t)((L_CFG_BAND & ~0x1F) | ((b + 1) & 0x1F));
    config_save();
  }
  L.have = false;
  L.marker = sweep_points / 2;
#ifdef DT_LITE_SMITH
  L.mk_ref = -1;
  L.des_active = 0;
#endif
}

L_NOINLINE static void l_band_step(int dir) {
  int b = dt_band + dir;
  if (b < 0) b = DT_BAND_COUNT - 1;
  if (b >= DT_BAND_COUNT) b = 0;
  l_open_band(b);
  L.dirty = true;
}

L_NOINLINE static void l_tune_apply(void) {
#ifdef DT_LITE_SMITH
  bool was_cal = l_cal_ok();
#endif
  dt_tune_set(L.tune_f);
#ifdef DT_LITE_SMITH
  if (l_cal_ok() != was_cal) L.dirty = true;
#endif
  L.tune_best = 0;
  L.live = true;
}

L_NOINLINE static void l_tune_open(void) {
  freq_t f = dt_band >= 0 ? (dt_target_freq ? dt_target_freq : dt_band_center(dt_band)) : 14200000;
  if (L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40) && L.res.f_dip >= frequency0 && L.res.f_dip <= frequency1) f = L.res.f_dip;
  L.tune_step = f >= 100000000 ? 2 : 1;
  freq_t st = l_tune_steps[L.tune_step];
  L.tune_f = (f + st / 2) / st * st;
  dt_enter();
  dt_tune_reset();
  l_tune_apply();
  l_go(LV_TUNE, 0);
}

L_NOINLINE static void l_tune_leave(void) {
  set_sweep_points(SWEEP_POINTS_MAX);
  if (dt_band >= 0) dt_select_band(dt_band);
#ifdef DT_LITE_SMITH
  else if (L.cust_f0 && L.cust_f1 > L.cust_f0) {
    int s = dt_cal_slot_for(L.cust_f0, L.cust_f1);
    if (s >= 0) load_properties(s);
    set_sweep_frequency(ST_START, L.cust_f0);
    set_sweep_frequency(ST_STOP, L.cust_f1);
  }
#endif
}

//------------------------------------------------------------------------------
// Number pad (issue #68): type the TARGET in Antenna Check, or the frequency in
// Tune Mode, then kHz or MHz. As on the H4.
//------------------------------------------------------------------------------
#define L_KP_Y     92                            // top of the 3 x 4 pad
#define L_KP_ROW_H ((L_KEYS_Y - L_KP_Y) / 4)
static const char l_kp_keys[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '.', '0', '<'};

L_NOINLINE static void l_kp_open(uint8_t target) {
#ifdef DT_LITE_SMITH
  // Safety: never leave CW RF transmitting while typing on the keypad
  if (target == LKP_SIGGEN && L.sg_on) { L.sg_on = 0; si5351_rf_output(false); }
#endif
  L.kp[0] = 0; L.kp_err = NULL; L.kp_target = target;
  l_go(LV_KEYPAD, 0);
}
static void l_kp_press(char c) {
  int n = strlen(L.kp);
  L.kp_err = NULL;
  if (c == '<') { if (n) L.kp[n - 1] = 0; }
  else if (n < L_KP_LEN && (c != '.' || !strchr(L.kp, '.'))) { L.kp[n] = c; L.kp[n + 1] = 0; }
  L.live = true;
}
// The typed text times unit (1000 or 1000000) in Hz; all ones when it is too big for a frequency
static freq_t l_kp_value(uint32_t unit) {
  uint32_t whole = 0, frac = 0, scale = unit, top = 0xFFFFFFFFu / unit;
  bool point = false;
  for (const char *p = L.kp; *p; p++) {
    if (*p == '.') { point = true; continue; }
    uint32_t d = (uint32_t)(*p - '0');
    if (point) { scale /= 10; frac += d * scale; }
    else if ((whole = whole * 10 + d) >= top) return 0xFFFFFFFFu;
  }
  return whole * unit + frac;
}
L_NOINLINE static void l_back(void);
static void l_kp_enter(uint32_t unit) {
#ifdef DT_LITE_SMITH
  if (L.kp_target == LKP_VF) {
    if (!L.kp[0]) { l_back(); return; }
    // Accept 0.72, .72, or 72 -> hundredths 30..99
    uint32_t v100 = strchr(L.kp, '.') ? l_kp_value(100) : l_kp_value(1);
    if (v100 < 30 || v100 > 99) { L.kp_err = "Enter 0.30 to 0.99"; L.live = true; return; }
    l_vf_save((int)v100);
    config_save();
    l_back();
    return;
  }
  if (L.kp_target == LKP_DELAY) {
    if (!L.kp[0]) { l_back(); return; }
    uint32_t ps = l_kp_value(unit);
    if (ps > 500000U) { L.kp_err = "Max 500 ns (500000 ps)"; L.live = true; return; }
    dt_edelay_ps = (int32_t)ps;
    l_back();
    return;
  }
#endif
  if (!L.kp[0]) { l_back(); return; }       // nothing typed: back unchanged
  freq_t f = l_kp_value(unit);
  if (L.kp_target == LKP_TARGET) {          // the TARGET: anywhere in the sweep on screen
    if (f < frequency0 || f > frequency1) { L.kp_err = "Outside this band's sweep"; L.live = true; return; }
    dt_target_freq = f;
    l_back();
    return;
  }
  if (f < 10000 || f > FREQUENCY_MAX) { L.kp_err = f < 10000 ? "Too low: 10 kHz or more" : "Too high for this unit"; L.live = true; return; }
#ifdef DT_LITE_SMITH
  if (L.kp_target == LKP_DESIGN) {
    if (f < 1800000U) { L.kp_err = "Min 1.8 MHz for antenna"; L.live = true; return; }
    L.des_freq = f;
    l_back();
    return;
  }
  if (L.kp_target == LKP_CUST_START) {
    L.cust_f0 = f;
    if (L.cust_f1 <= L.cust_f0) L.cust_f1 = L.cust_f0 < FREQUENCY_MAX - 1000000 ? L.cust_f0 + 1000000 : FREQUENCY_MAX;
    l_back();
    return;
  }
  if (L.kp_target == LKP_CUST_STOP) {
    if (f <= L.cust_f0) { L.kp_err = "Must be above START"; L.live = true; return; }
    L.cust_f1 = f;
    l_back();
    return;
  }
  if (L.kp_target == LKP_SIGGEN) {
    L.sg_f = f;
    while (L.tune_step > 0 && l_tune_steps[L.tune_step] > f / 10) L.tune_step--;
    l_back();
    return;
  }
#endif
  L.tune_f = f;
  while (L.tune_step > 0 && l_tune_steps[L.tune_step] > f / 10) L.tune_step--;   // a step that fits
  l_back();
  l_tune_apply();
}

//------------------------------------------------------------------------------
// Band Scan (HF 1.5-31 MHz, and in Extended Charts VHF/UHF 45-475 MHz)
//------------------------------------------------------------------------------
#define L_HF_LO    1500000
#define L_HF_HI   31000000
#define L_HF_BANDS 10
#ifdef DT_LITE_SMITH
#define L_VU_LO   45000000
#define L_VU_HI  475000000
#define L_VU_BANDS 9
static const uint8_t l_vu_bands[L_VU_BANDS] = {10, 19, 11, 20, 21, 12, 16, 13, 22};
static int l_scan_count(void) { return L.scan_vu ? L_VU_BANDS : L_HF_BANDS; }
static int l_scan_band(int k) { return L.scan_vu ? l_vu_bands[k] : k; }
#else
static int l_scan_count(void) { return L_HF_BANDS; }
static int l_scan_band(int k) { return k; }
#endif
L_NOINLINE static void l_hf_open(void) {
#ifdef DT_LITE_SMITH
  freq_t lo = L.scan_vu ? L_VU_LO : L_HF_LO, hi = L.scan_vu ? L_VU_HI : L_HF_HI;
#else
  freq_t lo = L_HF_LO, hi = L_HF_HI;
#endif
  int s = dt_cal_slot_for(lo, hi);
  L.hf_ok = s >= 0;
  L.have = false;
  if (L.hf_ok) {
    load_properties(s);
    set_sweep_points(SWEEP_POINTS_MAX);
    set_sweep_frequency(ST_START, lo);
    set_sweep_frequency(ST_STOP, hi);
    dt_enter();
  }
  L.marker = sweep_points / 2;
  l_go(LV_HF, 0);
}
// Lowest SWR inside band b. Narrow bands fall between sweep steps: interpolate at band centre.
static float l_hf_best(int b) {
  freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
  int n = sweep_points;
  float best = INFINITY;
  bool in = false;
  for (int i = 0; i < n; i++) {
    freq_t f = getFrequency(i);
    if (f >= lo && f <= hi) { float v = dt_swr_point(i); in = true; if (v < best) best = v; }
  }
  if (in || n < 2 || frequency1 <= frequency0) return best;
  float pos = (float)(lo / 2 + hi / 2 - frequency0) * (n - 1) / (float)(frequency1 - frequency0);
  int i = (int)pos;
  if (i < 0) i = 0;
  if (i >= n - 1) i = n - 2;
  float a = dt_swr_point(i), c = dt_swr_point(i + 1);
  if (!(a < 1e6f && c < 1e6f)) return INFINITY;            // either side off the scale: HIGH
  return a + (c - a) * (pos - i);
}
// The scanned band at f, or the nearest one
static int l_hf_band_at(freq_t f) {
  int best = l_scan_band(0), cnt = l_scan_count();
  freq_t bd = 0xFFFFFFFFU;
  for (int k = 0; k < cnt; k++) {
    int b = l_scan_band(k);
    freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
    if (f >= lo && f <= hi) return b;
    freq_t d = f < lo ? lo - f : f - hi;
    if (d < bd) { bd = d; best = b; }
  }
  return best;
}
L_NOINLINE static void l_hf_zoom(void) {
  if (!L.hf_ok) { l_go(LV_CAL_SETUP, 0); return; }
  l_open_band(l_hf_band_at(getFrequency(L.marker)));
  l_go(LV_CHECK, 0);
}

//------------------------------------------------------------------------------
// Calibration wizard (same part checks as the H4)
//------------------------------------------------------------------------------
L_NOINLINE static float l_mag2(float a, float b) { return a * a + b * b; }
static uint8_t l_cal_check(uint8_t step) {
  int n = sweep_points, v_load = 0, v_open = 0, v_short = 0, v_openload = 0, v_es = 0;
  if (step == 0) return 0;
  for (int i = 0; i < n; i++) {
    const float *o = cal_data[CAL_OPEN][i], *s = cal_data[CAL_SHORT][i], *l = cal_data[CAL_LOAD][i];
    float span2 = l_mag2(o[0] - s[0], o[1] - s[1]);
    if (step == 1) {
      if (l_mag2(o[0] + s[0], o[1] + s[1]) <= 0.81f * span2) continue;
      float mo2 = l_mag2(o[0], o[1]), ms2 = l_mag2(s[0], s[1]);
      if (s[0] * o[0] + s[1] * o[1] > 0 && mo2 < 4 * ms2 && ms2 < 4 * mo2) v_open++;
      else if (ms2 < mo2) v_load++;
      else v_openload++;
    } else {
      float dopen = l_mag2(l[0] - o[0], l[1] - o[1]);
      float dshort = l_mag2(l[0] - s[0], l[1] - s[1]);
      if (dopen < dshort) {
        if (dopen < 0.0625f * span2) {
          if (l_mag2(o[0] + s[0], o[1] + s[1]) <= 0.16f * span2) v_open++;
          else v_openload++;
        }
      } else if (dshort < 0.0625f * span2) v_short++;
      float op0 = o[0] - l[0], op1 = o[1] - l[1], sp0 = s[0] - l[0], sp1 = s[1] - l[1];
      if (l_mag2(op0 + sp0, op1 + sp1) > l_mag2(op0 - sp0, op1 - sp1)) v_es++;
    }
  }
  int half = n / 2;
  if (step == 2 && v_open + v_openload > half) return v_openload > v_open ? 4 : 1;
  if (v_openload > half) return 4;
  if (v_load > half) return 3;
  if (v_open > half) return 1;
  if (v_short > half) return 2;
  if (step == 2 && v_es > half) return 5;                              // OPEN and SHORT match: refuse with no IGNORE
  return 0;
}

#ifdef DT_LITE_SMITH
__attribute__((noinline, used)) void l_render(void);
#else
static void l_render(void);
#endif

L_NOINLINE static void l_cal_begin(uint8_t r) {
  L.cal_range = r;
  set_sweep_points(SWEEP_POINTS_MAX);
  set_sweep_frequency(ST_START, l_cal_ranges[r].lo);
  set_sweep_frequency(ST_STOP, l_cal_ranges[r].hi);
  cal_status = 0;
  L.cal_step = L.cal_warn = 0;
  l_go(LV_CAL_STEP, 0);
}

L_NOINLINE static void l_cal_advance(void) {
  L.cal_warn = 0;
  if (L.cal_step < 2) { L.cal_step++; L.dirty = true; return; }
  cal_done();
  dt_cal_repair();
  uint8_t slot = l_cal_ranges[L.cal_range].slot;
  current_props._reserved = 0;
  L.cal_bad = caldata_save(slot) != 0 || !caldata_verify(slot);
  l_go(LV_CAL_DONE, 0);
}

L_NOINLINE static void l_cal_measure(void) {
  l_busy();
  cal_collect(l_cal_type[L.cal_step]);
  L.cal_warn = l_cal_check(L.cal_step);
  if (!L.cal_warn) l_cal_advance();
  L.dirty = true;
}

//------------------------------------------------------------------------------
// Cable Check: length, far end, and (Extended Charts) per-band loss table
//------------------------------------------------------------------------------
#ifdef DT_LITE_SMITH
static void l_cable_fill_loss(void) {
  for (int i = 0; i < L_LOSS_TBL; i++) {
    freq_t f = dt_band_center(l_loss_bands[i]);
    if (f >= frequency0 && f <= frequency1) {
      float db = dt_cable_loss_at(f);
      if (db < 0.0f) db = 0.0f;
      if (db > 99.0f) db = 99.0f;
      L.cab_tbl[i] = (int16_t)(db * 100.0f + 0.5f);
    }
  }
}
#endif
// Keep Cable Check coax jog steps in RAM until measurement, unit change, or exit (PR #109)
static void l_save_coax(void) {
  if (L_CFG_COAX != L.saved_coax) {
    config_save();
    L.saved_coax = L_CFG_COAX;
  }
}
L_NOINLINE static void l_cable_measure(void) {
  l_save_coax();
  l_busy();
  int sa = dt_cal_slot_for(3000000, 28000000), sb = dt_cal_slot_for(50000000, 200000000);
#ifdef DT_LITE_SMITH
  int sc = dt_cal_slot_for(860000000, 930000000);
  if (sc == sa || sc == sb) sc = -1;
  for (int i = 0; i < L_LOSS_TBL; i++) L.cab_tbl[i] = -1;
  dt_cable_t a = {0}, b = {0}, c = {0};
  if (sa >= 0) {
    load_properties(sa);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&a, 3600000, 28000000);
    if (!(a.flags & DT_CABLE_LOADED)) l_cable_fill_loss();
  }
  float len_a = 299792458.0f * l_cur_vf() * a.delay / 2.0f;
  if (sb >= 0) {
    load_properties(sb);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&b, 50000000, 146000000);
    if (!(b.flags & DT_CABLE_LOADED)) l_cable_fill_loss();
  }
  if (sc >= 0) {
    load_properties(sc);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&c, 868000000, 915000000);
    if (!(c.flags & DT_CABLE_LOADED)) l_cable_fill_loss();
  }
  bool a_ok = (a.flags & DT_CABLE_VALID) && !(a.flags & DT_CABLE_ALIAS);
  bool b_ok = (b.flags & DT_CABLE_VALID) && !(b.flags & DT_CABLE_ALIAS);
  // Upstream short-cable fix (ee368b1): only prefer VHF/UHF below 5 m when far-end agrees
  L.cab = b_ok && (!a_ok || (len_a < 5.0f && (b.flags & DT_CABLE_SHORT) == (a.flags & DT_CABLE_SHORT)))
          ? b : a_ok ? a : (a.flags ? a : b.flags ? b : c);
#else
  int s = sa >= 0 ? sa : sb;
  L.cab.flags = 0;
  if (s >= 0) {
    load_properties(s);
    dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
    dt_cable_analyze(&L.cab, cal_frequency0, cal_frequency1);
  }
#endif
  L.cab_done = 1;
  if (dt_band >= 0) dt_select_band(dt_band);
  L.dirty = true;
}

#ifdef DT_LITE_SMITH
// Grouped Band Picker metadata: HF (0..9), V/U (10..15), LoRa (16..18), Services (19..23)
static const struct { const char *name; uint8_t first, count; } l_band_grps[4] = {
  {"HF",   DT_BAND_HF_FIRST,   DT_BAND_VU_FIRST - DT_BAND_HF_FIRST},
  {"V/U",  DT_BAND_VU_FIRST,   DT_BAND_LORA_FIRST - DT_BAND_VU_FIRST},
  {"LoRa", DT_BAND_LORA_FIRST, DT_BAND_SVC_FIRST - DT_BAND_LORA_FIRST},
  {"SVC",  DT_BAND_SVC_FIRST,  DT_BAND_COUNT - DT_BAND_SVC_FIRST},
};
static int l_grp_for_band(int b) {
  for (int g = 0; g < 4; g++)
    if (b >= l_band_grps[g].first && b < l_band_grps[g].first + l_band_grps[g].count) return g;
  return 0;
}
L_NOINLINE static void l_open_bands_at(int b) {
  if (b < 0 || b >= DT_BAND_COUNT) b = 5;
  L.band_grp = (uint8_t)l_grp_for_band(b);
  l_go(LV_BANDS, (uint8_t)(b - l_band_grps[L.band_grp].first));
}
// Custom Sweep launcher: applies [L.cust_f0, L.cust_f1] with best matching cal slot
L_NOINLINE static void l_custom_init(void) {
  if (!L.cust_f0 || L.cust_f1 <= L.cust_f0) {
    L.cust_f0 = frequency0 >= 10000 && frequency1 > frequency0 ? frequency0 : 14000000;
    L.cust_f1 = frequency1 > L.cust_f0 ? frequency1 : 14350000;
  }
}
L_NOINLINE static void l_custom_launch(uint8_t view) {
  l_custom_init();
  dt_band = -1;
  int s = dt_cal_slot_for(L.cust_f0, L.cust_f1);
  if (s >= 0) load_properties(s);
  else cal_status &= ~CALSTAT_APPLY;
  set_sweep_points(SWEEP_POINTS_MAX);
  set_sweep_frequency(ST_START, L.cust_f0);
  set_sweep_frequency(ST_STOP, L.cust_f1);
  dt_target_freq = L.cust_f0 / 2 + L.cust_f1 / 2;
  dt_enter();
  L.have = false;
  L.marker = sweep_points / 2;
  l_go(view, 0);
}
// S21 Through complex 0 dB + 0 deg normalization: stores raw PORT 2 magnitude & phase
L_NOINLINE static void l_s21_capture_thru(void) {
  l_busy();
  int n = sweep_points;
  if (n > SWEEP_POINTS_MAX) n = SWEEP_POINTS_MAX;
  dt_sweep_now(frequency0, frequency1, n);
  for (int i = 0; i < n; i++) {
    l_s21_ref[i]  = (int16_t)(l_s21_raw_db(i) * 100.0f);
    l_s21_pref[i] = (int16_t)(vna_atan2f_deg(measured[1][i][1], measured[1][i][0]) * 100.0f);
  }
  l_s21_f0 = frequency0; l_s21_f1 = frequency1; l_s21_ok = (uint8_t)n;
  L.have = true;
  L.dirty = true;
}
L_NOINLINE static void l_match_open(uint8_t from, freq_t f, float r, float x) {
  L.match_from = from;
  L.match_f = f ? f : 14200000;
  L.match_r = r;
  L.match_x = x;
  l_go(LV_MATCH, 0);
}
// CW RF Signal Generator on PORT 1 (Si5351 RF output; keeps CLK2 codec MCLK alive!)
L_NOINLINE static void l_siggen_apply(void) {
  sweep_mode &= ~SWEEP_ENABLE;
  if (L.sg_on) {
    si5351_rf_output(true);
    si5351_set_frequency(L.sg_f, L.sg_pwr);
  } else {
    si5351_rf_output(false);
  }
}
L_NOINLINE static void l_siggen_open(void) {
  if (!L.sg_f) L.sg_f = dt_target_freq ? dt_target_freq : (L.tune_f ? L.tune_f : 14200000);
  if (L.sg_pwr > 3) L.sg_pwr = 1;                // default 4 mA
  L.sg_on = 0;                                   // always start with RF OFF
  l_siggen_apply();
  l_go(LV_SIGGEN, 0);
}
L_NOINLINE static void l_siggen_leave(void) {
  L.sg_on = 0;
  si5351_rf_output(true);
  set_power(SI5351_CLK_DRIVE_STRENGTH_AUTO);
  sweep_mode |= SWEEP_ENABLE;
  if (dt_band >= 0) dt_select_band(dt_band);
}
// Visual Cable Fault Graph (Hann-windowed inverse DFT of S11 across distance 0..D_max)
// Re-references S11 to active Port Z (50/75 ohm), avoids 1x alias wrap, blanks Hann mainlobe,
// and uses high-resolution VHF/UHF calibration automatically on 8x short-cable zoom.
L_NOINLINE static void l_tdr_measure(void) {
  l_busy();
  int shf = dt_cal_slot_for(3000000, 28000000);
  int svu = dt_cal_slot_for(50000000, 200000000);
  int z = L.tdr_zoom & 3;
  bool use_vu = (svu >= 0 && (shf < 0 || z == 3));
  int s = use_vu ? svu : shf;
  if (s < 0) { L.tdr_ok = 0; L.tdr_err = 1; L.dirty = true; return; }
  L.tdr_err = 0;
  load_properties(s);
  dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
  int n = sweep_points;
  float df = (float)(cal_frequency1 - cal_frequency0) / (float)(n - 1);
  float vf = l_cur_vf();
  int div = use_vu ? (shf < 0 ? (1 << z) : 1) : (1 << z);
  // Cap normalized delay at 0.94 on 1x so k = L_TDR_N - 1 stays outside the d=0 alias sidelobe
  float span_scale = (div == 1) ? 0.94f : 1.0f;
  l_tdr_dmax = 299792458.0f * vf * span_scale / (2.0f * df * (float)div);
  float sum_w = 0.5f * (float)(n - 1);
  float hw_s, hw_c;
  vna_sincosf(1.0f / (float)(n - 1), &hw_s, &hw_c);
  // Skip the Hann window mainlobe around d = 0 (2.5 DFT bins)
  int k_min = (int)(2.5f * (float)div * (float)(L_TDR_N - 1) / (span_scale * (float)(n - 1))) + 2;
  if (k_min < 3) k_min = 3;
  if (k_min > L_TDR_N - 4) k_min = L_TDR_N - 4;
  float pk_m = 0.0f, pk_mag = 0.0f;
  int pk_k = k_min;
  int32_t save_ed = dt_edelay_ps;
  dt_edelay_ps = 0;                              // TDR always measures physical distance from PORT 1
  dt_work_owner = DT_WORK_TDR;
  for (int k = 0; k < L_TDR_N; k++) {
    float norm_tau = span_scale * (float)k / ((float)(L_TDR_N - 1) * (float)div);
    float ds, dc, s0, c0;
    vna_sincosf(norm_tau, &ds, &dc);
    // Compensate f0 start-frequency phase offset so real part > 0 = OPEN (+G), < 0 = SHORT (-G)
    vna_sincosf((float)cal_frequency0 * norm_tau / df, &s0, &c0);
    float cr = 1.0f, ci = 0.0f, wc = 1.0f, ws = 0.0f, re = 0.0f, im = 0.0f;
    for (int i = 0; i < n; i++) {
      float w = 0.5f * (1.0f - wc);
      float gr, gi, rv, xv;
      dt_point(i, &gr, &gi, &rv, &xv);
      re += w * (gr * cr - gi * ci);
      im += w * (gr * ci + gi * cr);
      float ncr = cr * dc - ci * ds, nci = cr * ds + ci * dc;
      cr = ncr; ci = nci;
      float nwc = wc * hw_c - ws * hw_s, nws = wc * hw_s + ws * hw_c;
      wc = nwc; ws = nws;
    }
    float mag = vna_sqrtf(re * re + im * im) / sum_w;
    if (mag > 1.0f) mag = 1.0f;
    float re0 = re * c0 - im * s0;
    int q = (int)(mag * 127.0f + 0.5f);
    if (q > 127) q = 127;
    l_tdr[k] = (int8_t)(re0 < 0.0f ? -q : q);
    if (k >= k_min && mag > pk_mag) { pk_mag = mag; pk_k = k; }
  }
  dt_edelay_ps = save_ed;
  pk_m = (float)pk_k * l_tdr_dmax / (float)(L_TDR_N - 1);
  l_tdr_pk_m = pk_m; l_tdr_pk_mag = pk_mag;
  L.marker = (int16_t)pk_k;
  L.tdr_ok = 1;
  if (dt_band >= 0) dt_select_band(dt_band);
  L.dirty = true;
}
// Jump TDR cursor circularly to the next distinct reflection peak (multi-fault inspection!)
L_NOINLINE static void l_tdr_next_peak(void) {
  if (!L.tdr_ok) return;
  int start = L.marker < 3 ? 3 : L.marker;
  for (int step = 1; step < L_TDR_N - 3; step++) {
    int k = 3 + ((start - 3 + step) % (L_TDR_N - 4));
    int a = l_tdr[k] < 0 ? -l_tdr[k] : l_tdr[k];
    int al = l_tdr[k - 1] < 0 ? -l_tdr[k - 1] : l_tdr[k - 1];
    int ar = l_tdr[k + 1] < 0 ? -l_tdr[k + 1] : l_tdr[k + 1];
    if (a >= 19 && a >= al && a > ar) { L.marker = (int16_t)k; L.live = true; return; }
  }
  if (l_tdr_dmax > 0.01f) {
    L.marker = (int16_t)(l_tdr_pk_m / l_tdr_dmax * (L_TDR_N - 1) + 0.5f);
    L.live = true;
  }
}
#endif

//------------------------------------------------------------------------------
// Coax Test: velocity factor from a known length, impedance from open and short
//------------------------------------------------------------------------------
#define L_CX_NOCAL   1
#define L_CX_LOADED  2
#define L_CX_LONG    3
#define L_CX_NOSHORT 4
#define L_CX_SHORTED 5
static const int16_t l_cx_steps[3] = {1, 10, 100};   // 0.1, 1, 10 ft or m

static void l_cx_restore(void) {
  if (dt_band >= 0) dt_select_band(dt_band);
  else { int sl = dt_any_cal_slot(); if (sl >= 0) load_properties(sl); }
}
L_NOINLINE static void l_cx_open(void) {
  l_busy();
  L.cx_err = 0;
  if (dt_coaxtest_open(&L.cx) < 0) L.cx_err = L_CX_NOCAL;
  else if (!(L.cx.flags & DT_CABLE_VALID)) L.cx_err = L_CX_NOCAL;
  else if (L.cx.flags & DT_CABLE_LOADED) L.cx_err = L_CX_LOADED;
  else if (L.cx.flags & DT_CABLE_ALIAS) L.cx_err = L_CX_LONG;
  else if (L.cx.flags & DT_CABLE_SHORT) L.cx_err = L_CX_SHORTED;
  else L.cx_step = 2;
  l_cx_restore();
  L.dirty = true;
}
L_NOINLINE static void l_cx_short(void) {
  l_busy();
  dt_cable_t c;
  float z = dt_coaxtest_z0(&c);
  L.cx_err = 0;
  if (z < 0) L.cx_err = L_CX_NOSHORT;
  else { L.cx_z0 = z; L.cx_step = 3; }
  l_cx_restore();
  L.dirty = true;
}
// Real length in metres, 0 if not given
static float l_cx_len_m(void) {
  float v = L.cx_len10 / 10.0f;
  return (L_CFG_FLAGS & L_FLAG_METRES) ? v : v / 3.28084f;
}

//------------------------------------------------------------------------------
// Screens
//------------------------------------------------------------------------------
#ifdef DT_LITE_SMITH
// Iconic Flipper Zero / Flipper One dotted scrollbar on the right edge of lists
L_NOINLINE static void l_scrollbar(int ty, int th, int top, int vis, int n) {
  if (n <= vis) return;
  for (int y = ty + 1; y < ty + th - 1; y += 3) l_fill(L_W - 6, y, 1, 1, T->muted);
  int kh = th * vis / n;
  if (kh < 18) kh = 18;
  int max_top = n - vis;
  if (top > max_top) top = max_top;
  int ky = ty + (max_top > 0 ? (th - kh) * top / max_top : 0);
  l_fill(L_W - 8, ky + 1, 5, kh - 2, T->strong);
  l_fill(L_W - 7, ky,     3, 1,      T->strong);
  l_fill(L_W - 7, ky + kh - 1, 3, 1, T->strong);
}
// Unified Flipper hardware list & app launcher:
// icon_base >= 0 -> spacious size-2 icon launcher (Home / RF Lab), unboxed rows + solid inverted focus pill
// icon_base < 0  -> clean ledger list (Settings / Calibrate), open rows with hairline rules + solid inverted focus pill
L_NOINLINE static void l_flist(const char *title, const char *right, pixel_t rc, int n, int icon_base,
                               const char *(*label)(int), const char *(*value)(int)) {
  bool iconic = icon_base >= 0;
  int rows = iconic ? L_FROWS : L_ROWS;
  int rh   = iconic ? L_FROW_H : L_ROW_H;
  int y0   = L_BAR_H + (iconic ? 5 : 4);
  if (L.sel < L.top) L.top = L.sel;
  if (L.sel >= L.top + rows) L.top = L.sel - rows + 1;
  int max_top = n > rows ? n - rows : 0;
  if (L.top > max_top) L.top = (uint8_t)max_top;
  l_title_c(title, right, rc);
  l_clr();
  bool scr = n > rows;
  int cw = scr ? L_W - 20 : L_W - 12;
  int rx = 6 + cw - 8;
  int fh1 = l_font_h(1), fh2 = l_font_h(2);
  int vis = n < rows ? n : rows;
  for (int r = 0; r < vis; r++) {
    int i = L.top + r, y = y0 + r * rh;
    if (i >= n) break;
    bool on = i == L.sel;
    pixel_t bg = on ? T->accent : T->bg;
    if (on) {
      l_card(6, y, cw, rh - 3, 3);
    } else if (!iconic) {
      l_fill(10, y + rh - 2, cw - 8, 1, T->rule);
    }
    if (iconic) {
      l_app_icon(icon_base + i, 19, y + (rh - 3) / 2, on ? T->on_accent : T->strong, on ? T->on_accent : T->accent);
      l_text(32, y + (rh - 3 - fh2) / 2, 0, 2, on ? T->on_accent : T->strong, bg, label(i));
    } else {
      l_text(14, y + (rh - 3 - fh1) / 2, 0, 1, on ? T->on_accent : T->strong, bg, label(i));
    }
    if (value) {
      const char *v = value(i);
      if (v) {
        pixel_t vc = on ? T->on_accent : !strcmp(v, "OK") ? T->good : !strcmp(v, "NO CAL") ? T->warn : T->muted;
        l_text(rx, y + (rh - 3 - fh1) / 2, 2, 1, vc, bg, v);
      }
    }
  }
  if (scr) l_scrollbar(y0 + 1, rows * rh - 5, L.top, rows, n);
}
static inline void l_list(const char *title, const char *right, pixel_t rc, bool numbered, int n,
                          const char *(*label)(int), const char *(*value)(int)) {
  (void)numbered;
  l_flist(title, right, rc, n, -1, label, value);
}
#else
static void l_list(const char *title, const char *right, pixel_t rc, bool numbered, int n,
                   const char *(*label)(int), const char *(*value)(int)) {
  if (L.sel < L.top) L.top = L.sel;
  if (L.sel >= L.top + L_ROWS) L.top = L.sel - L_ROWS + 1;
  l_title_c(title, right, rc);
  int fh2 = l_font_h(2), fh1 = l_font_h(1);
  for (int r = 0; r < L_ROWS; r++) {
    int i = L.top + r, y = L_BAR_H + r * L_ROW_H;
    bool on = i == L.sel && i < n;
    pixel_t bg = on ? T->panel : T->bg;
    l_fill(0, y, L_W, L_ROW_H, bg);
    if (i >= n) continue;
    if (on) l_fa(0, y, 4, L_ROW_H - 1);
    else    l_fill(0, y + L_ROW_H - 1, L_W, 1, T->rule);
    int lx = 10;
    if (numbered) {
      int num = i + 1;
      char nb[3] = {(char)('0' + num / 10), (char)('0' + num % 10), 0};
      l_text(lx, y + (L_ROW_H - fh1) / 2, 0, 1, T->muted, bg, nb);
      lx += 18;
    }
    l_text(lx, y + (L_ROW_H - fh2) / 2, 0, 2, on ? T->accent_text : T->text, bg, label(i));
    int rx = L_W - 8;
    if (on) { l_tri_right(L_W - 10, y + L_ROW_H / 2, 4, T->accent_text); rx = L_W - 18; }
    if (value) {
      const char *v = value(i);
      if (v) {
        pixel_t vc = !strcmp(v, "OK") ? T->good : !strcmp(v, "NO CAL") ? T->warn : (on ? T->accent_text : T->muted);
        l_text(rx, y + (L_ROW_H - fh1) / 2, 2, 1, vc, bg, v);
      }
    }
  }
  // the strip between the last row and the keys: clear what the last screen left there
  l_bg(0, L_BAR_H + L_ROWS * L_ROW_H, L_W, L_KEYS_Y - L_BAR_H - L_ROWS * L_ROW_H);
}
#endif

static inline const char *l_menu_label(int i) { return l_menu[i]; }
static const char *l_menu_value(int i) {
  static const char *const gen[3] = {"Si5351", "MS5351", "SWC5351"};
  if ((i == LM_CHECK || i == LM_CHART || i == LM_SMITH || i == LM_RX) && dt_band >= 0) {
#ifdef DT_LITE_SMITH
    const char *bn = dt_bands[dt_band].name;
    // Prevent wide service names ("ADS-B 1090", "LoRa 915", "GMRS/FRS") from overlapping "Antenna Check"
    if (i == LM_CHECK && strlen(bn) > 7) {
      if (bn[0] == 'A' && bn[1] == 'D') return "ADS-B";
      if (bn[0] == 'L') return "LoRa";
      if (bn[0] == 'G') return "GMRS";
    }
    return bn;
#else
    return dt_bands[dt_band].name;
#endif
  }
  if (i == LM_TUNE) return "one freq";
#ifdef DT_LITE_SMITH
  if (i == LM_HF)   return "HF / VU";
  if (i == LM_CABLE) {
    static char vfb[10];
    if (l_vf_on()) { plot_printf(vfb, sizeof vfb, "VF 0.%02d", l_vf_hh()); return vfb; }
    return l_coax[L_CFG_COAX].name;
  }
  if (i == LM_TOOLS) return "11 tools";
  if (i == LM_SET)   return l_themes[L_THEME_IDX].name;
  if (i == LM_REFZ)  return (L_CFG_FLAGS & DT_FLAG_Z75) ? "75 " OHM : "50 " OHM;
  if (i == LM_AVG)   return L_AVG_MODE == 2 ? "4x" : L_AVG_MODE == 1 ? "2x" : "1x";
  if (i == LM_QREF)  return "SWR / Cut";
#else
  if (i == LM_HF)   return "HF";
  if (i == LM_CABLE) return l_coax[L_CFG_COAX].name;
  if (i == LM_COAX) return "Z0, VF";
#endif
  if (i == LM_CAL)  return l_any_cal() ? "OK" : "NO CAL";
  if (i == LM_THEME) return l_themes[L_THEME_IDX].name;
  if (i == LM_GEN) return gen[config._band_mode % 3];
  if (i == LM_ROT) return (L_CFG_FLAGS & L_FLAG_ROT_ALT) ? "turned" : "ports up";
  if (i == LM_JOG) return (L_CFG_FLAGS & L_FLAG_JOG_REV) ? "reversed" : "normal";
  if (i == LM_PWR) return (L_CFG_BAND & L_BAND_PWR_MENU) ? "menu" : "last band";
  if (i == LM_ITU) return dt_itu_name(dt_itu);
#ifndef DT_LITE_SMITH
  if (i == LM_LINK) return VNA_MODE(VNA_MODE_CONNECTION) ? "serial port" : "USB";
#endif
  if (i == LM_TOUCH) return "landscape";
  if (i == LM_DFU) return L.dfu_armed ? "press again" : "DFU mode";
  return NULL;
}
static const char *l_set_label(int i) { return l_menu[LM_THEME + i]; }
static const char *l_set_value(int i) { return l_menu_value(LM_THEME + i); }
#ifdef DT_LITE_SMITH
static const char *l_tools_label(int i) { return l_tools_menu[i]; }
static const char *l_tools_value(int i) {
  static const char *const sub[LT_COUNT] = {
    "Yagi/PVC", "S11 dB", "P1>P2", "Balun", "Span", "L/Stub", "CW RF", "L C Q", "Fault", "BVD Q", "Z0 VF"
  };
  return sub[i];
}
// Grouped Band Picker (4 minimal Flipper tabs + unboxed rows + solid focus pill + dotted scrollbar)
L_NOINLINE static void l_bands_screen(void) {
  int g = L.band_grp & 3;
  int first = l_band_grps[g].first, n = l_band_grps[g].count;
  if (L.sel >= n) L.sel = 0;
  if (L.sel < L.top) L.top = L.sel;
  if (L.sel >= L.top + L_BAND_ROWS) L.top = L.sel - L_BAND_ROWS + 1;
  int max_top = n > L_BAND_ROWS ? n - L_BAND_ROWS : 0;
  if (L.top > max_top) L.top = (uint8_t)max_top;
  l_title("BANDS", l_band_grps[g].name);
  l_clr();
  int tw = (L_W - 12) / 4, fh1 = l_font_h(1);
  for (int t = 0; t < 4; t++) {
    bool act = t == g;
    int tx = 6 + t * tw + 1, ty = L_BAR_H + 4, bw = tw - 2, bh = 18;
    if (act) l_card(tx, ty, bw, bh, 6);
    l_text(tx + bw / 2, ty + (bh - fh1) / 2, 1, 1, act ? T->on_accent : T->muted, act ? T->accent : T->bg, l_band_grps[t].name);
  }
  l_hline(L_BAND_Y - 2, T->border);
  bool scr = n > L_BAND_ROWS;
  int cw = scr ? L_W - 20 : L_W - 12;
  int rx = 6 + cw - 8;
  int vis = n < L_BAND_ROWS ? n : L_BAND_ROWS;
  for (int r = 0; r < vis; r++) {
    int i = L.top + r, y = L_BAND_Y + r * L_ROW_H;
    if (i >= n) break;
    bool on = i == L.sel;
    int bi = first + i;
    pixel_t bg = on ? T->accent : T->bg;
    if (on) l_card(6, y, cw, L_ROW_H - 3, 3);
    else    l_fill(10, y + L_ROW_H - 2, cw - 8, 1, T->rule);
    l_text(14, y + (L_ROW_H - 3 - fh1) / 2, 0, 1, on ? T->on_accent : T->strong, bg, dt_bands[bi].name);
    bool noc = dt_band_cal_slot(bi) < 0;
    l_text(rx, y + (L_ROW_H - 3 - fh1) / 2, 2, 1, on ? T->on_accent : noc ? T->warn : T->muted, bg, noc ? "NO CAL" : "CAL");
  }
  if (scr) l_scrollbar(L_BAND_Y + 1, L_BAND_ROWS * L_ROW_H - 5, L.top, L_BAND_ROWS, n);
  l_keys_m("GROUP", "NEXT", "OPEN");
}
#endif
static const char *l_cal_value(int i) {
#ifdef DT_LITE_SMITH
  static const char *const span[L_CAL_PRESETS] = {"1.5" NDASH "31 MHz", "45" NDASH "475 MHz", "800" NDASH "1000", "940" NDASH "1300"};
#else
  static const char *const span[L_CAL_PRESETS] = {"1.5" NDASH "31 MHz", "45" NDASH "475 MHz", "800" NDASH "1000"};
#endif
  return span[i];
}
#ifndef DT_LITE_SMITH
static const char *l_band_label(int i) { return dt_bands[i].name; }
static const char *l_band_value(int i) { return dt_band_cal_slot(i) >= 0 ? NULL : "NO CAL"; }
#endif
static const char *l_cal_label(int i) { return l_cal_ranges[i].name; }

// SWR verdict color (matches H4: green <= 1.5, text <= 2.0, warn > 2.0)
static pixel_t l_swr_color(float swr) { return swr <= 1.5f ? T->good : swr <= 2.0f ? T->text : T->warn; }
// A label on the left and a value on the right, small font, with optional bottom rule
L_NOINLINE static void l_row_r(int y, int rh, int lx, const char *label, const char *value, pixel_t vc, bool rule) {
  int ty = y + (rh - l_font_h(1)) / 2;
  int lw = l_t1(lx, ty, T->muted, label);
  l_textf(L_W - 8, ty, 2, 1, vc, T->bg, L_W - lx - 16 - lw, value);
  if (rule && !l_live) l_hline(y + rh - 1, T->rule);
}
L_NOINLINE static void l_row(int y, const char *label, const char *value, pixel_t vc) {
  l_row_r(y, 16, 8, label, value, vc, true);
}
L_NOINLINE static void l_rowt(int y, const char *label, const char *value) {
  l_row(y, label, value, T->text);
}
#ifdef DT_LITE_SMITH
L_NOINLINE static void l_row15(int y, const char *label, const char *value, pixel_t vc) {
  l_row_r(y, 15, 8, label, value, vc, true);
}
L_NOINLINE static void l_verdict(pixel_t tc, const char *tag) {
  l_fill(L_W - 68, L_BAR_H + 4, 60, 18, tc);
  l_text(L_W - 38, L_BAR_H + 7, 1, 1, T->on_accent, tc, tag);
}
#endif

// Helper: map a frequency to a pixel x inside [gx, gx + gw - 1]
L_NOINLINE static int l_freq_x(int gx, int gw, freq_t f) {
  if (frequency1 <= frequency0 || f <= frequency0) return gx;
  if (f >= frequency1) return gx + gw - 1;
  return gx + (int)((float)(f - frequency0) / (float)(frequency1 - frequency0) * (float)(gw - 1));
}
L_NOINLINE static void l_band_span(int gx, int gw, int *bx0, int *bx1) {
  *bx0 = *bx1 = -1;
  if (dt_band >= 0 && frequency1 > frequency0) {
    *bx0 = l_freq_x(gx + 1, gw - 2, dt_band_lo(dt_band));
    *bx1 = l_freq_x(gx + 1, gw - 2, dt_band_hi(dt_band));
  }
}
#define L_CHART_X 20
#define L_CHART_W (L_W - L_CHART_X - 8)
L_NOINLINE static void l_swr_grid(int gy, int gh, int16_t *grid, pixel_t *gcol) {
  for (int k = 1; k <= 4; k++) {
    grid[k - 1] = gy + gh - 2 - (k - 1) * (gh - 3) / 3;
    gcol[k - 1] = k == 2 ? T->two_line : T->rule;
  }
  if (!l_live) {
    for (int k = 0; k < 4; k++) {
      char d[2] = {(char)('1' + k), 0};
      l_tr1(L_CHART_X - 4, grid[k] - 5, k == 1 ? T->two_line : T->muted, d);
    }
  }
}
L_NOINLINE static void l_mhz_ends(int gx, int y, int gw) {
  if (l_live || frequency1 <= frequency0) return;
  char b[16];
#ifdef DT_LITE_SMITH
  const char *fmt = frequency1 >= 1000000000U ? "%.1f" : frequency1 >= 100000000U ? "%.2f" : "%.3f";
  plot_printf(b, sizeof b, fmt, ARG_F((float)frequency0 / 1e6f));
  l_t1(gx, y, T->muted, b);
  plot_printf(b, sizeof b, fmt, ARG_F((float)frequency1 / 1e6f));
  l_tr1(gx + gw, y, T->muted, b);
#else
  plot_printf(b, sizeof b, "%.3f", ARG_F((float)frequency0 / 1e6f));
  l_t1(gx, y, T->muted, b);
  plot_printf(b, sizeof b, "%.3f", ARG_F((float)frequency1 / 1e6f));
  l_tr1(gx + gw, y, T->muted, b);
#endif
}
#ifdef DT_LITE_SMITH
static int l_clamp_mk(int n) {
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = (int16_t)(n - 1);
  return L.marker;
}
static int l_mkx(int gx, int gw, int n, int idx) {
  return n > 1 ? gx + 1 + idx * (gw - 4) / (n - 1) : gx + 1;
}
#endif
L_NOINLINE static void l_mhz_axis(int gx, int y, int gw) {
  if (l_live || frequency1 <= frequency0) return;
  l_mhz_ends(gx, y, gw);
  l_tc1(gx + gw / 2, y, T->muted, "MHz");
}

#ifdef DT_LITE_SMITH
// Unified strip-by-strip 1D scope curve renderer (single DDA engine for SWR, LogMag, S21, Choke, R+jX, LCR, TDR)
// y1[i], y2[i]: 0 = bottom (gy+gh-2), 254 = top (gy+1), 255 = hidden. Passing 1 struct pointer saves ~1.4 KB Flash!
typedef struct {
  int16_t gx, gy, gw, gh, n;
  const uint8_t *y1, *y2;
  const int16_t *grid;
  const pixel_t *gcol;
  int16_t ng, dash_y, bx0, bx1, mk1, mk2, dash_mk;
  pixel_t c1, c2, cmk2;
  uint8_t wrap;
} l_plot_t;

L_NOINLINE static void l_plot(const l_plot_t *p) {
  int n = p->n, gx = p->gx, gy = p->gy, gw = p->gw, gh = p->gh;
  if (n < 2) return;
  int span = gw - 2, den = n - 1, x = gx, xr = 0, p1 = -1, p2 = -1;
  for (int i = 0; i < n; i++) {
    int nx = x, nxr = xr + span;
    while (nxr >= den) { nxr -= den; nx++; }
    int xe = i + 1 < n ? nx : gx + gw;
    for (int col = x; col < xe; col++) {
      bool in_b = p->bx1 > p->bx0 && col >= p->bx0 && col <= p->bx1;
      l_fill(col, gy, 1, gh, in_b ? T->band_fill : T->bg);
      for (int k = 0; k < p->ng; k++) {
        if (p->grid[k] == p->dash_y) { if (((col - gx) & 7) < 4) l_fill(col, p->grid[k], 1, 1, p->gcol[k]); }
        else l_fill(col, p->grid[k], 1, 1, p->gcol[k]);
      }
      if (p->bx1 > p->bx0 && (col == p->bx0 || col == p->bx1)) l_fill(col, gy, 1, gh, T->accent);
      if (p->dash_mk == col) {
        for (int ty = gy; ty < gy + gh; ty += 5) l_fill(col, ty, 1, ty + 2 <= gy + gh ? 2 : gy + gh - ty, T->accent);
      }
      if (p->mk2 == col) l_fill(col, gy, 1, gh, p->cmk2);
      if (p->mk1 == col) l_fill(col, gy, 1, gh, T->strong);
    }
    int tw = xe - x;
    if (tw < 2) tw = 2;
    if (x + tw > gx + gw) tw = gx + gw - x;
    if (p->y2 && p->y2[i] != 255) {
      int y = gy + gh - 2 - (int)p->y2[i] * (gh - 3) / 254;
      int y0 = p2 < 0 ? y : (p2 < y ? p2 : y), y1 = p2 < 0 ? y : (p2 > y ? p2 : y);
      l_fill(x, y0, tw, y1 - y0 + (p->c2 == T->muted ? 1 : 2), p->c2);
      p2 = y;
    } else p2 = -1;
    if (p->y1 && p->y1[i] != 255) {
      int y = gy + gh - 2 - (int)p->y1[i] * (gh - 3) / 254;
      int y0 = p1 < 0 ? y : (p1 < y ? p1 : y), y1 = p1 < 0 ? y : (p1 > y ? p1 : y);
      if (p->wrap && p1 >= 0 && (y1 - y0) > gh / 2) { y0 = y; y1 = y; }
      l_fill(x, y0, tw, y1 - y0 + 2, p->c1);
      p1 = y;
    } else p1 = -1;
    x = nx; xr = nxr;
  }
}

static uint8_t l_q254(float t) {
  if (!(t > 0.0f)) return 0;
  if (t >= 1.0f) return 254;
  return (uint8_t)(t * 254.0f + 0.5f);
}

static void l_curve(int gx, int gy, int gw, int gh, float top, const int16_t *grid, const pixel_t *gcol, int ng,
                    int dash_y, int bx0, int bx1, int target_x, int mark) {
  int n = sweep_points;
  if (n < 2) return;
  uint8_t *y1 = dt_work_buf.scratch, *y2 = dt_work_buf.scratch + SWEEP_POINTS_MAX;
  dt_work_owner = DT_WORK_PLOT;
  bool ghost = l_ghost_ok_k(0);
  for (int i = 0; i < n; i++) {
    float v = dt_swr_point(i);
    if (!(v < top)) v = top;
    y1[i] = l_q254((v - 1.0f) / (top - 1.0f));
    if (ghost && l_ghost[i]) {
      float gv = 1.0f + (float)(l_ghost[i] - 1) * 3.0f / 254.0f;
      if (gv > top) gv = top;
      y2[i] = l_q254((gv - 1.0f) / (top - 1.0f));
    } else y2[i] = 255;
  }
  int refx = (L.view == LV_CHART && L.mk_ref >= 0 && L.mk_ref < n) ? l_mkx(gx - 1, gw + 2, n, L.mk_ref) : -1;
  l_plot_t p = { gx, gy, gw, gh, n, y1, ghost ? y2 : NULL, grid, gcol, ng, dash_y, bx0, bx1, mark, refx, target_x,
                 T->trace_color, T->muted, T->muted, 0 };
  l_plot(&p);
}
#else
// SWR curve across the sweep, 1:1 at the bottom to top:1 at the top, drawn strip by
// strip so live sweeps never flicker. Supports H4 band shading, dashed 2:1 line,
// vertical target/marker line, and dip line.
static void l_curve(int gx, int gy, int gw, int gh, float top, const int16_t *grid, const pixel_t *gcol, int ng,
                    int dash_y, int bx0, int bx1, int target_x, int mark) {
  int n = sweep_points, py = -1;
  if (n < 2) return;
  int span = gw - 2, den = n - 1, x = gx, xr = 0;
  for (int i = 0; i < n; i++) {
    int nx = x, nxr = xr + span;
    while (nxr >= den) { nxr -= den; nx++; }
    int xe = i + 1 < n ? nx : gx + gw;
    for (int col = x; col < xe; col++) {
      bool in_band = bx1 > bx0 && col >= bx0 && col <= bx1;
      l_fill(col, gy, 1, gh, in_band ? T->band_fill : T->bg);
      for (int k = 0; k < ng; k++) {
        if (grid[k] == dash_y) { if (((col - gx) & 7) < 4) l_fill(col, grid[k], 1, 1, gcol[k]); }
        else l_fill(col, grid[k], 1, 1, gcol[k]);
      }
      if (bx1 > bx0 && (col == bx0 || col == bx1)) l_fill(col, gy, 1, gh, T->accent);
      if (target_x == col) {
        for (int ty = gy; ty < gy + gh; ty += 5) l_fill(col, ty, 1, ty + 2 <= gy + gh ? 2 : gy + gh - ty, T->accent);
      }
      if (mark == col) l_fill(col, gy, 1, gh, T->strong);
    }
    int tw = xe - x;
    if (tw < 2) tw = 2;
    if (x + tw > gx + gw) tw = gx + gw - x;
    float v = dt_swr_point(i);
    if (!(v < top)) v = top;
    if (v < 1.0f) v = 1.0f;
    int y = gy + gh - 2 - (int)((v - 1.0f) / (top - 1.0f) * (gh - 3));
    int y0 = py < 0 ? y : (py < y ? py : y), y1 = py < 0 ? y : (py > y ? py : y);
    l_fill(x, y0, tw, y1 - y0 + 2, T->trace_color);
    py = y;
    x = nx; xr = nxr;
  }
}
#endif

// Marker Hero Strip shared by SWR Chart, Smith Chart, R + jX Chart, LogMag, Band Scan
static void l_chart_hero(int mk) {
  char b[36];
  const int lx = 8, rx = L_W - 8, ty1 = L_BAR_H + 4, ty2 = L_BAR_H + 29;
  if (!l_live) {
#ifdef DT_LITE_SMITH
    l_hero(48);
    l_tp1(148, L_BAR_H + 10, T->muted, L.view == LV_LOGMAG ? "S11" : "SWR");
#else
    l_hero(46);
    l_tp1(150, L_BAR_H + 10, T->muted, "SWR");
#endif
  }
  if (!L.have || sweep_points < 2) {
    l_tf4(L_XY(lx, ty1), L_TF(0, 2, 138, 1), T->muted, "Sweeping...");
    l_tf4(L_XY(rx, ty1), L_TF(2, 2, 54, 1),  T->muted, "-");
    l_tf4(L_XY(lx, ty2), L_TF(0, 1, L_W - 16, 1), T->muted, "");
    return;
  }
  float gr, gi, r, x, v = dt_swr_point(mk);
  dt_point(mk, &gr, &gi, &r, &x);
  freq_t mf = getFrequency(mk);
  l_fmt_mhz(b, sizeof b, mf);
  l_tf4(L_XY(lx, ty1), L_TF(0, 2, 138, 1), T->strong, b);
#ifdef DT_LITE_SMITH
  if (L.view == LV_LOGMAG) {
    float db = l_s11_db(mk);
    plot_printf(b, sizeof b, "%.1f", ARG_F(db));
    l_tf4(L_XY(rx, ty1), L_TF(2, 2, 54, 1), db <= -14.0f ? T->good : db <= -9.5f ? T->text : T->warn, b);
  } else
#endif
  {
    l_fmt_swr(b, sizeof b, v);
    l_tf4(L_XY(rx, ty1), L_TF(2, 2, 54, 1), v < 9.995f ? l_swr_color(v) : T->warn, b);
  }
#ifdef DT_LITE_SMITH
  if (L.mk_ref >= 0 && L.mk_ref < sweep_points && L.view != LV_HF) {
    l_fmt_df(b, sizeof b, (int32_t)mf - (int32_t)getFrequency(L.mk_ref));
    l_tf4(L_XY(lx, ty2), L_TF(0, 1, 118, 1), T->accent_text, b);
    if (L.view == LV_LOGMAG) {
      plot_printf(b, sizeof b, "dB %+.1f", ARG_F(l_s11_db(mk) - l_s11_db(L.mk_ref)));
    } else {
      float vr = dt_swr_point(L.mk_ref);
      if (v < 9.99f && vr < 9.99f) plot_printf(b, sizeof b, "dSWR %+.2f", ARG_F(v - vr));
      else strcpy(b, "dSWR -");
    }
    l_tf4(L_XY(rx, ty2), L_TF(2, 1, 102, 1), T->strong, b);
    return;
  }
#endif
  if (vna_isinff(r) || vna_isinff(x)) b[0] = 0;
  else l_fmt_z(b, sizeof b, "Z ", r, x);
#ifdef DT_LITE_SMITH
  l_tf4(L_XY(lx, ty2), L_TF(0, 1, 146, 1), T->text, b);
  if (L.view == LV_SMITH || L.view == LV_RX) l_fmt_lc(b, sizeof b, mf, x);
  else l_fmt_rl(b, sizeof b, "RL ", v);
  l_tf4(L_XY(rx, ty2), L_TF(2, 1, 76, 1), T->muted, b);
#else
  l_tf4(L_XY(lx, ty2), L_TF(0, 1, 148, 1), T->text, b);
  l_fmt_rl(b, sizeof b, "RL ", v);
  l_tf4(L_XY(rx, ty2), L_TF(2, 1, 76, 1), T->muted, b);
#endif
}

L_NOINLINE static void l_check_screen(void) {
  char b[36];
  freq_t target = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
  bool ok = L.have && (L.res.flags & 0x80) && !(L.res.flags & 0x40);
  uint8_t mode = !L.have ? 0 : !ok ? 1 : 2;          // the layout changes with these: draw it all
  if (mode != L.mode) l_live = false;
  L.mode = mode;
#ifdef DT_LITE_SMITH
  // Flipper / Braun Industrial Antenna Check: Open Hero + Full-Width Telemetry Rows + Trim Bar + Scope Plot
  l_title("ANTENNA", l_s11_right(dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM"));
  if (!l_live) {
    l_clr();
    l_hero(70);                                      // y = 20..89 (3px breathing room under huge SWR)
    l_tp1(10, L_BAR_H + 3, T->muted, "SWR AT TARGET");
  }
  float t_swr = 99, t_r = 0, t_x = 0;
  if (ok) dt_at_freq(target, &t_swr, &t_r, &t_x);
  if (mode == 0) {
    l_tp2(10, L_BAR_H + 26, T->muted, "Sweeping...");
  } else if (mode == 1) {
    l_tp2(10, L_BAR_H + 18, T->warn, "No load");
    l_tp1(10, L_BAR_H + 44, T->muted, "Check coax & connector.");
  } else {
    l_fmt_swr(b, sizeof b, t_swr);
    l_tf4(L_XY(10, L_BAR_H + 15), L_TF(0, 5, 138, 1), T->strong, b);
    bool flat = (L.res.flags & 0x20) != 0;
    const char *tag = flat ? "FLAT" : t_swr <= 1.5f ? "GOOD" : t_swr <= 2.0f ? "OK" : "HIGH";
    pixel_t tc = flat ? T->warn : l_swr_color(t_swr);
    l_verdict(tc, tag);
    if (l_cal_ok() && !flat) l_swr_leds(L_W - 78, L_BAR_H + 28, t_swr, T->panel);
    else l_fp(L_W - 80, L_BAR_H + 26, 74, 12);
    plot_printf(b, sizeof b, "%.0f%% FWD", ARG_F(l_fwd_pct(t_swr)));
    l_tf4(L_XY(L_W - 8, L_BAR_H + 46), L_TF(2, 1, 74, 1), T->muted, b);
  }
  // 5 Full-Width Clean Instrument Ledger Rows (y = 90..164, zero impedance clipping!)
  const int rh = 15;
  int y = 90;
  if (ok) {
    plot_printf(b, sizeof b, "%.2f @ %.3f", ARG_F(L.res.swr), ARG_F((float)L.res.f_dip / 1e6f));
    l_row15(y, "BEST DIP", b, T->strong); y += rh;
    l_fmt_z(b, sizeof b, "", t_r, t_x);
    l_row15(y, "Z (TAP=MATCH)", b, T->accent_text); y += rh;
    l_fmt_bw(b, sizeof b, &L.res);
    l_row15(y, "2:1 BANDWIDTH", b, T->text); y += rh;
  } else {
    if (!l_live) {
      l_row15(y, "BEST DIP", "-", T->muted);
      l_row15(y + rh, "Z (TAP=MATCH)", "-", T->muted);
      l_row15(y + 2 * rh, "2:1 BANDWIDTH", "-", T->muted);
    }
    y += 3 * rh;
  }
  l_fmt_mhz(b, sizeof b, target);
  if (!l_live) {
    l_t1(8, y + 2, T->muted, "TARGET (TAP)");
    l_hline(y + rh - 1, T->rule);
  }
  l_tf4(L_XY(228, y + 1), L_TF(2, 1, 80, 0), T->accent_text, b);
  l_frame(144, y, 88, rh - 1, 1, T->border);
  y += rh;
  l_row15(y, "MODE (TAP/PUSH)", dt_band >= 0 ? dt_mode_name(dt_mode) : "-", T->accent_text);
  // Trim Guidance Strip (y = 167..190) — upgrades to physical inch/mm cut when launched from Ant Designer!
  const char *sub = "";
  char subbuf[24];
  pixel_t ac = T->muted;
  int icon = 0;
  b[0] = 0;
  bool des_ok = L.des_active && L.des_de_m > 0.01f && L.des_freq > 0 &&
                target >= L.des_freq * 3 / 4 && target <= L.des_freq + L.des_freq / 4;
  if (!l_cal_ok()) { strcpy(b, "NOT CALIBRATED"); sub = "Press CAL"; ac = T->warn; icon = 3; }
  else if (ok && !(L.res.flags & 0x20) && L.res.swr < 10.0f) {
    float ratio = (float)L.res.f_dip / (float)target;
    float pct = (ratio < 1.0f ? 1.0f - ratio : ratio - 1.0f) * 100.0f;
    if (L.res.flags & 0x01)      { strcpy(b, "SHORTEN"); icon = -1; }
    else if (L.res.flags & 0x02) { strcpy(b, "LENGTHEN"); icon = 1; }
    else if (des_ok && pct < 1.5f && t_swr > 1.7f && (t_r < 35.0f || t_r > 75.0f)) {
      strcpy(b, "RES OK: MATCH"); sub = "tap Z"; icon = 4;
    } else if (pct < 0.3f)       { strcpy(b, "ON TARGET"); icon = 2; }
    else if (des_ok) {
      float dl_m = (pct * 0.01f) * (L.des_de_m * 0.5f);
      if (L.des_cm) plot_printf(b, sizeof b, "%s %.0fmm/S", ratio < 1.0f ? "TRIM" : "ADD", ARG_F(dl_m * 1000.0f));
      else          plot_printf(b, sizeof b, "%s %.2f\"/S", ratio < 1.0f ? "TRIM" : "ADD", ARG_F(dl_m * 39.3701f));
      icon = ratio < 1.0f ? -1 : 1;
    } else {
      plot_printf(b, sizeof b, "%s %.1f%%", ratio < 1.0f ? "SHORTEN" : "LENGTHEN", ARG_F(pct));
      icon = ratio < 1.0f ? -1 : 1;
    }
    ac = icon == 2 ? T->good : T->accent_text;
    if (L.res.flags & 0x03) sub = "outside";
    else if (icon == -1 || icon == 1) {
      freq_t diff = L.res.f_dip > target ? L.res.f_dip - target : target - L.res.f_dip;
      if (diff >= 1000000) plot_printf(subbuf, sizeof subbuf, "%.2fM %s", ARG_F(diff / 1e6f), icon < 0 ? "lo" : "hi");
      else                 plot_printf(subbuf, sizeof subbuf, "%uk %s", (unsigned)(diff / 1000), icon < 0 ? "lo" : "hi");
      sub = subbuf;
    }
  } else if (ok) { strcpy(b, "NO DIP"); sub = L.res.swr >= 10.0f ? "swr >= 10" : "broadband"; icon = 4; }
  pixel_t tbg = icon == 3 ? T->bg : T->panel;
  if (!l_live) l_card(8, 167, L_W - 16, 23, icon == 3 ? 7 : 1);
  l_fill(12, 169, 18, 19, tbg);
  if (icon == -1) l_tri_down(20, 178, 5, T->accent_text);
  else if (icon == 1) l_tri_up(20, 178, 5, T->accent_text);
  else if (icon == 2) l_check(14, 173, 10, 2, T->good);
  else if (icon == 3) l_warn_icon(20, 172, 13, T->warn, tbg);
  else if (icon == 4) l_info_icon(12, 171, T->muted);
  l_textf(34, 173, 0, 1, ac, tbg, 126, b);
  l_textf(L_W - 14, 173, 2, 1, T->muted, tbg, 64, sub);
  // Crisp Hardware Mini SWR Plot (y = 195..264)
  int gx = 8, gy = 195, gw = L_W - 16, gh = 69;
  int y2 = gy + 1 + (gh - 2) * 2 / 3;
  const int16_t grid[1] = {(int16_t)y2};
  const pixel_t gcol[1] = {T->two_line};
  int bx0, bx1;
  l_band_span(gx, gw, &bx0, &bx1);
  if (L.have && sweep_points > 1) {
    int tx = (target >= frequency0 && target <= frequency1) ? l_freq_x(gx + 1, gw - 2, target) : -1;
    int dx = ok ? l_freq_x(gx + 1, gw - 2, L.res.f_dip) : -1;
    l_curve(gx + 1, gy + 1, gw - 2, gh - 2, 4.0f, grid, gcol, 1, y2, bx0, bx1, tx, dx);
  } else if (!l_live) {
    if (bx1 > bx0) l_fill(bx0, gy + 1, bx1 - bx0 + 1, gh - 2, T->band_fill);
    for (int col = gx + 1; col < gx + gw - 1; col++)
      if (((col - (gx + 1)) & 7) < 4) l_fill(col, y2, 1, 1, T->two_line);
  }
  l_scope_fr(gx, gy, gw, gh);
  {
    pixel_t lbg = (bx1 > bx0 && gx + 4 >= bx0 && gx + 4 <= bx1) ? T->band_fill : T->bg;
    l_text(gx + 5, y2 - 12, 0, 1, T->two_line, lbg, "2:1");
  }
  l_mhz_axis(gx, gy + gh + 3, gw);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, l_cal_ok() ? "BANDS" : "CAL");
#else
  l_title("ANTENNA CHECK", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
  const int hh = 72, rh = 16;
  if (!l_live) {
    l_clr();
    l_hero(hh);
    l_tp1(10, L_BAR_H + 4, T->muted, "SWR AT TARGET");
  }
  float t_swr = 99, t_r = 0, t_x = 0;
  if (ok) dt_at_freq(target, &t_swr, &t_r, &t_x);
  if (mode == 0) l_tp2(10, L_BAR_H + 28, T->muted, "Sweeping...");
  else if (mode == 1) {
    l_tp2(10, L_BAR_H + 18, T->warn, "No load");
    l_tp1(10, L_BAR_H + 44, T->muted, "Check coax and connector.");
  } else {
    l_fmt_swr(b, sizeof b, t_swr);
    l_tf4(L_XY(8, L_BAR_H + 16), L_TF(0, 5, 150, 1), T->strong, b);
    bool flat = (L.res.flags & 0x20) != 0;
    const char *tag = flat ? "FLAT" : t_swr <= 1.5f ? "GOOD" : t_swr <= 2.0f ? "OK" : "HIGH";
    pixel_t tc = flat ? T->warn : l_swr_color(t_swr);
    l_tf4(L_XY(L_W - 8, L_BAR_H + 18), L_TF(2, 2, 72, 1), tc, tag);
    int sy = L_BAR_H + 48;
    if (l_cal_ok() && !flat) l_draw_stars_bg(L_W - 74, sy, l_stars(t_swr), T->panel);
    else l_fp(L_W - 74, sy, 66, 10);
  }
  int y = L_BAR_H + hh;
  if (ok) {
    plot_printf(b, sizeof b, "%.2f at %.3f", ARG_F(L.res.swr), ARG_F((float)L.res.f_dip / 1e6f));
    l_row_r(y, rh, 8, "BEST SWR", b, T->text, true); y += rh;
    l_fmt_z(b, sizeof b, "", t_r, t_x);
    l_row_r(y, rh, 8, "Z AT TARGET", b, T->text, true); y += rh;
  } else {
    if (!l_live) {
      l_row_r(y, rh, 8, "BEST SWR", "-", T->muted, true);
      l_row_r(y + rh, rh, 8, "Z AT TARGET", "-", T->muted, true);
    }
    y += 2 * rh;
  }
  l_fmt_mhz(b, sizeof b, target);
  if (!l_live) {
    l_t1(8, y + 3, T->muted, "TARGET (TAP)");
    l_hline(y + rh - 1, T->rule);
  }
  l_tf4(L_XY(228, y + 2), L_TF(2, 1, 80, 0), T->accent_text, b);
  l_frame(144, y, 88, rh - 1, 1, T->accent);
  y += rh;
  l_row_r(y, rh, 18, "MODE (TAP/PUSH)", dt_band >= 0 ? dt_mode_name(dt_mode) : "-", T->accent_text, true);
  y += rh;
  const char *sub = "";
  char subbuf[36];
  pixel_t ac = T->muted;
  int icon = 0;
  b[0] = 0;
  if (!l_cal_ok()) { strcpy(b, "NOT CALIBRATED"); sub = "Press CAL to calibrate."; ac = T->warn; icon = 3; }
  else if (ok && !(L.res.flags & 0x20)) {
    float ratio = (float)L.res.f_dip / (float)target;
    float pct = (ratio < 1.0f ? 1.0f - ratio : ratio - 1.0f) * 100.0f;
    if (L.res.flags & 0x01)      { strcpy(b, "SHORTEN"); icon = -1; }
    else if (L.res.flags & 0x02) { strcpy(b, "LENGTHEN"); icon = 1; }
    else if (pct < 0.3f)         { strcpy(b, "ON TARGET"); icon = 2; }
    else {
      plot_printf(b, sizeof b, "%s %.1f%%", ratio < 1.0f ? "SHORTEN" : "LENGTHEN", ARG_F(pct));
      icon = ratio < 1.0f ? -1 : 1;
    }
    ac = icon == 2 ? T->good : T->accent_text;
    if (L.res.flags & 0x03) sub = "dip is outside the sweep";
    else if (icon == -1 || icon == 1) {
      freq_t diff = L.res.f_dip > target ? L.res.f_dip - target : target - L.res.f_dip;
      if (diff >= 1000000) plot_printf(subbuf, sizeof subbuf, "dip %.2f MHz %s", ARG_F(diff / 1e6f), icon < 0 ? "below" : "above");
      else                 plot_printf(subbuf, sizeof subbuf, "dip %u kHz %s", (unsigned)(diff / 1000), icon < 0 ? "below" : "above");
      sub = subbuf;
    }
  } else if (ok) { strcpy(b, "NO DIP"); sub = "Dummy load, coax or broadband."; icon = 4; }
  l_bg(8, y + 2, 18, 22);
  if (icon == -1) l_tri_down(16, y + 12, 6, T->accent_text);
  else if (icon == 1) l_tri_up(16, y + 12, 6, T->accent_text);
  else if (icon == 2) l_check(10, y + 6, 12, 2, T->good);
  else if (icon == 3) l_warn_icon(16, y + 5, 14, T->warn, T->bg);
  else if (icon == 4) l_info_icon(9, y + 4, T->muted);
  l_tf4(L_XY(28, 158), L_TF(0, 2, L_W - 36, 0), ac, b);
  l_tf4(L_XY(28, 177), L_TF(0, 1, L_W - 36, 0), T->muted, sub);
  if (!l_live) l_hline(y + 35, T->border);
  int gx = 10, gy = 195, gw = L_W - 20, gh = 70;
  int y2 = gy + 1 + (gh - 2) * 2 / 3;
  const int16_t grid[1] = {(int16_t)y2};
  const pixel_t gcol[1] = {T->two_line};
  int bx0, bx1;
  l_band_span(gx, gw, &bx0, &bx1);
  if (L.have && sweep_points > 1) {
    int tx = (target >= frequency0 && target <= frequency1) ? l_freq_x(gx + 1, gw - 2, target) : -1;
    int dx = ok ? l_freq_x(gx + 1, gw - 2, L.res.f_dip) : -1;
    l_curve(gx + 1, gy + 1, gw - 2, gh - 2, 4.0f, grid, gcol, 1, y2, bx0, bx1, tx, dx);
  } else if (!l_live) {
    if (bx1 > bx0) l_fill(bx0, gy + 1, bx1 - bx0 + 1, gh - 2, T->band_fill);
    for (int col = gx + 1; col < gx + gw - 1; col++)
      if (((col - (gx + 1)) & 7) < 4) l_fill(col, y2, 1, 1, T->two_line);
  }
  l_fr1(gx, gy, gw, gh);
  {
    pixel_t lbg = (bx1 > bx0 && gx + 4 >= bx0 && gx + 4 <= bx1) ? T->band_fill : T->bg;
    l_text(gx + 4, y2 - 12, 0, 1, T->two_line, lbg, "2:1");
  }
  l_mhz_axis(gx, gy + gh + 3, gw);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, l_cal_ok() ? "BANDS" : "CAL");
#endif
}

L_NOINLINE static void l_tune_screen(void) {
  char b[36];
#ifdef DT_LITE_SMITH
  l_title_c("TUNE MODE", !l_cal_ok() ? "NO CAL" : l_s11_right(NULL), !l_cal_ok() ? T->warn : T->text);
#else
  l_title0("TUNE MODE");
#endif
#ifdef DT_LITE_SMITH
  // Flipper / Braun Industrial Tune Mode: Open Hero + Tactile Freq Deck + Full-Width Impedance Rows + Precision SWR Bar
  if (!l_live) {
    l_clr();
    l_hero(70);
    l_tp1(10, L_BAR_H + 3, T->muted, "LIVE SWR");
  }
  bool ok = L.tune_swr > 0 && L.tune_swr < 9.995f;
  l_fmt_swr(b, sizeof b, L.tune_swr);
  l_tf4(L_XY(10, L_BAR_H + 15), L_TF(0, 5, 138, 1), T->strong, b);
  const char *tag = !ok ? "HIGH" : L.tune_swr <= 1.5f ? "GOOD" : L.tune_swr <= 2.0f ? "OK" : "HIGH";
  pixel_t tc = ok ? l_swr_color(L.tune_swr) : T->warn;
  l_verdict(tc, tag);
  b[0] = 0;
  if (L.tune_best > 0 && L.tune_best < 9.995f) plot_printf(b, sizeof b, "best %.2f", ARG_F(L.tune_best));
  l_tf4(L_XY(L_W - 8, L_BAR_H + 26), L_TF(2, 1, 76, 1), T->muted, b);
  l_swr_leds(L_W - 78, L_BAR_H + 46, ok ? L.tune_swr : 9.9f, T->panel);
  // Tactile Flipper Keycap Frequency Deck (y = 92..126, tappable -> Keypad)
  if (!l_live) l_card(8, 92, L_W - 16, 32, 2);
  l_fmt_mhz(b, sizeof b, L.tune_f);
  l_tf4(L_XY(16, 99), L_TF(0, 2, 140, 0), T->strong, b);
  plot_printf(b, sizeof b, "STEP %uk", (unsigned)(l_tune_steps[L.tune_step] / 1000));
  l_tf4(L_XY(L_W - 16, 102), L_TF(2, 1, 66, 0), T->accent_text, b);
  // 4 Full-Width Instrument Rows (y = 132..196, zero impedance truncation!)
  int y = 132;
  l_fmt_z(b, sizeof b, "", L.tune_r, L.tune_x);
  l_row(y, "Z (TAP=MATCH)", b, T->accent_text); y += 16;
  l_fmt_lc(b, sizeof b, L.tune_f, L.tune_x);
  l_rowt(y, "EQUIV. L / C", b); y += 16;
  if (ok) l_fmt_rl(b, sizeof b, "", L.tune_swr); else strcpy(b, "-");
  l_rowt(y, "RETURN LOSS", b); y += 16;
  if (ok) {
    float fwd = l_fwd_pct(L.tune_swr);
    plot_printf(b, sizeof b, "%.1f%% / %.1f%%", ARG_F(fwd), ARG_F(100.0f - fwd));
  } else strcpy(b, "-");
  l_row(y, "FWD / REFL", b, ok ? T->good : T->muted);
  // Open Hardware Precision SWR Gauge (y = 206..266)
  int mx = 8, my = 222, mw = L_W - 16, mh = 24;
  if (!l_live) l_t1(mx, 206, T->muted, "SWR METER");
  float v = L.tune_swr > 0 ? L.tune_swr : 3.0f;
  if (!(v < 3.0f)) v = 3.0f;
  int w = (int)((v - 1.0f) / 2.0f * (mw - 4));
  if (w < 2) w = 2;
  if (w > mw - 4) w = mw - 4;
  pixel_t bc = v <= 1.5f ? T->good : v <= 2.0f ? T->accent : T->warn;
  l_bg(mx, my - 3, mw, 3);
  l_bg(mx, my + mh, mw, 3);
  l_fill(mx + 2, my + 2, w, mh - 4, bc);
  if (w < mw - 4) l_fp(mx + 2 + w, my + 2, mw - 4 - w, mh - 4);
  l_frame(mx, my, mw, mh, 2, T->border);
  if (L.tune_best > 0 && L.tune_best < 3.0f) {
    int bx = mx + 2 + (int)((L.tune_best - 1.0f) / 2.0f * (mw - 6));
    l_fill(bx, my - 3, 2, mh + 6, T->strong);
  }
  if (!l_live) {
    l_t1(mx, my + mh + 6, T->muted, "1");
    l_tc1(mx + mw / 4, my + mh + 6, T->good, "1.5");
    l_tc1(mx + mw / 2, my + mh + 6, T->accent_text, "2");
    l_tr1(mx + mw, my + mh + 6, T->warn, "3+");
  }
  l_keys_plain("MENU", "STEP", "-", "+");
#else
  const int hh = 72;
  if (!l_live) {
    l_clr();
    l_hero(hh);
    l_tp1(10, L_BAR_H + 4, T->muted, "SWR");
  }
  bool ok = L.tune_swr > 0 && L.tune_swr < 9.995f;
  l_fmt_swr(b, sizeof b, L.tune_swr);
  l_tf4(L_XY(8, L_BAR_H + 16), L_TF(0, 5, 150, 1), T->strong, b);
  const char *tag = !ok ? "HIGH" : L.tune_swr <= 1.5f ? "GOOD" : L.tune_swr <= 2.0f ? "OK" : "HIGH";
  l_tf4(L_XY(L_W - 8, L_BAR_H + 8), L_TF(2, 2, 72, 1), ok ? l_swr_color(L.tune_swr) : T->warn, tag);
  b[0] = 0;
  if (L.tune_best > 0 && L.tune_best < 9.995f) plot_printf(b, sizeof b, "best %.2f", ARG_F(L.tune_best));
  l_tf4(L_XY(L_W - 8, L_BAR_H + 32), L_TF(2, 1, 76, 1), T->muted, b);
  l_draw_stars_bg(L_W - 74, L_BAR_H + 50, ok ? l_stars(L.tune_swr) : 0, T->panel);
  int y = L_BAR_H + hh;
  if (!l_live) {
    l_t1(8, y + 4, T->muted, "FREQUENCY (TAP TO TYPE)");
    l_frame(8, y + 18, L_W - 16, 26, 1, T->accent);
  }
  l_fmt_mhz(b, sizeof b, L.tune_f);
  l_tf4(L_XY(14, 114), L_TF(0, 2, L_W - 28, 0), T->accent_text, b);
  y += 48;
  plot_printf(b, sizeof b, "%u kHz", (unsigned)(l_tune_steps[L.tune_step] / 1000));
  l_rowt(y, "STEP", b); y += 16;
  l_fmt_z(b, sizeof b, "", L.tune_r, L.tune_x);
  l_rowt(y, "IMPEDANCE", b); y += 16;
  if (ok) l_fmt_rl(b, sizeof b, "", L.tune_swr); else strcpy(b, "-");
  l_rowt(y, "RETURN LOSS", b); y += 22;
  int mx = 8, my = y + 14, mw = L_W - 16, mh = 22;
  if (!l_live) l_t1(mx, y, T->muted, "SWR METER");
  float v = L.tune_swr > 0 ? L.tune_swr : 3.0f;
  if (!(v < 3.0f)) v = 3.0f;
  int w = (int)((v - 1.0f) / 2.0f * (mw - 2));
  if (w < 2) w = 2;
  if (w > mw - 2) w = mw - 2;
  pixel_t bc = v <= 1.5f ? T->good : v <= 2.0f ? T->accent : T->warn;
  l_bg(mx, my - 3, mw, 3);
  l_bg(mx, my + mh, mw, 3);
  l_fill(mx + 1, my + 1, w, mh - 2, bc);
  if (w < mw - 2) l_fp(mx + 1 + w, my + 1, mw - 2 - w, mh - 2);
  l_fr1(mx, my, mw, mh);
  if (L.tune_best > 0 && L.tune_best < 3.0f) {
    int bx = mx + 1 + (int)((L.tune_best - 1.0f) / 2.0f * (mw - 4));
    l_fill(bx, my - 3, 2, mh + 6, T->strong);
  }
  if (!l_live) {
    l_t1(mx, my + mh + 5, T->muted, "1");
    l_tc1(mx + mw / 4, my + mh + 5, T->muted, "1.5");
    l_tc1(mx + mw / 2, my + mh + 5, T->muted, "2");
    l_tr1(mx + mw, my + mh + 5, T->muted, "3+");
  }
  l_keys_plain("MENU", "STEP", "-", "+");
#endif
}

L_NOINLINE static void l_chart_screen(void) {
#ifdef DT_LITE_SMITH
  bool zm = L.swr_zoom != 0;
  l_title(zm ? "SWR 1-2" : "SWR CHART", l_s11_right(dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM"));
#else
  l_title("SWR CHART", dt_band >= 0 ? dt_bands[dt_band].name : NULL);
#endif
  if (!l_live) l_clr();
  int n = sweep_points;
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  l_chart_hero(L.marker);
  int gx = L_CHART_X, gy = 72, gw = L_CHART_W, gh = 188;
  int16_t grid[4]; pixel_t gcol[4];
  int ng = 4, dash_y;
  float top = 4.0f;
#ifdef DT_LITE_SMITH
  if (zm) {
    top = 2.0f; ng = 3;
    grid[0] = (int16_t)(gy + gh - 2);             gcol[0] = T->rule;
    grid[1] = (int16_t)(gy + gh - 2 - (gh - 3) / 2); gcol[1] = T->good;
    grid[2] = (int16_t)(gy + 1);                  gcol[2] = T->two_line;
    dash_y = grid[1];
    if (!l_live) {
      l_tr1(L_CHART_X - 3, grid[0] - 5, T->muted, "1");
      l_tr1(L_CHART_X - 3, grid[1] - 5, T->good, "1.5");
      l_tr1(L_CHART_X - 3, grid[2] - 5, T->accent_text, "2");
    }
  } else
#endif
  {
    l_swr_grid(gy, gh, grid, gcol);
    dash_y = grid[1];
  }
#ifdef DT_LITE_SMITH
  if (!l_live && frequency1 > frequency0) {
    l_mhz_ends(gx, gy + gh + 4, gw);
    l_pill(68, gy + gh + 2, 34, 16, "MIN", false);
    const char *hl = !l_ghost_ok_k(0) ? "HOLD" : L.ghost_env ? "CLR" : "ENV";
    l_pill(105, gy + gh + 2, 42, 16, hl, l_ghost_ok_k(0));
    l_pill(150, gy + gh + 2, 34, 16, "dM", L.mk_ref >= 0);
  }
#else
  l_mhz_axis(gx, gy + gh + 4, gw);
#endif
  int bx0, bx1;
  l_band_span(gx, gw, &bx0, &bx1);
  if (L.have && n > 1) {
    int mkx = gx + 1 + L.marker * (gw - 4) / (n - 1);
    l_curve(gx + 1, gy + 1, gw - 2, gh - 2, top, grid, gcol, ng, dash_y, bx0, bx1, -1, mkx);
  } else if (!l_live) {
    for (int k = 0; k < ng; k++) l_fill(gx + 1, grid[k], gw - 2, 1, gcol[k]);
  }
#ifdef DT_LITE_SMITH
  l_scope_fr(gx, gy, gw, gh);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "CHART");
#else
  l_fr1(gx, gy, gw, gh);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "BANDS");
#endif
}

#ifdef DT_LITE_SMITH
// One point of a circle outline, drawn only where it falls inside the chart
#define L_SM_CX (L_W / 2)
#define L_SM_CY 163
#define L_SM_R  80
static int16_t l_sm_box[4];                       // grid dots are drawn only inside this box (x0, y0, x1, y1)
static void l_sm_dot(int x, int y, pixel_t c) {
  int dx = x - L_SM_CX, dy = y - L_SM_CY;
  if (x < l_sm_box[0] || x > l_sm_box[2] || y < l_sm_box[1] || y > l_sm_box[3]) return;
  if (dx * dx + dy * dy <= L_SM_R * L_SM_R + L_SM_R) l_fill(x, y, 1, 1, c);
}
static void l_sm_grow(int x, int y) {              // widen the box to hold a wiped spot (with its edges)
  if (x - 4 < l_sm_box[0]) l_sm_box[0] = x - 4;
  if (y - 4 < l_sm_box[1]) l_sm_box[1] = y - 4;
  if (x + 5 > l_sm_box[2]) l_sm_box[2] = x + 5;
  if (y + 5 > l_sm_box[3]) l_sm_box[3] = y + 5;
}
static void l_sm_circle(int cx, int cy, int r, pixel_t c) {
  for (int x = r, y = 0, e = 1 - r; x >= y; y++) {
    l_sm_dot(cx + x, cy + y, c); l_sm_dot(cx - x, cy + y, c); l_sm_dot(cx + x, cy - y, c); l_sm_dot(cx - x, cy - y, c);
    l_sm_dot(cx + y, cy + x, c); l_sm_dot(cx - y, cy + x, c); l_sm_dot(cx + y, cy - x, c); l_sm_dot(cx - y, cy - x, c);
    if (e < 0) e += 2 * y + 3; else { e += 2 * (y - x) + 5; x--; }
  }
}
// Where a reflection vector Gamma lands on the chart (re-referenced to active 50/75 ohm Port Z!)
static void l_sm_xy(int i, int *x, int *y) {
  float re, im, r, xv;
  dt_point(i, &re, &im, &r, &xv);
  float m2 = re * re + im * im;
  if (!(m2 <= 1.0f)) {
    if (m2 > 1.0f) { float k = 1.0f / vna_sqrtf(m2); re *= k; im *= k; }
    else { re = 0.0f; im = 0.0f; }
  }
  float fx = re * (float)(L_SM_R - 1), fy = im * (float)(L_SM_R - 1);
  *x = L_SM_CX + (int)(fx >= 0.0f ? fx + 0.5f : fx - 0.5f);
  *y = L_SM_CY - (int)(fy >= 0.0f ? fy + 0.5f : fy - 0.5f);
}
// The trace now on screen (offsets from the chart's corner). A new sweep wipes only the
// segments that moved, repairs the grid just there and redraws.
#define l_sm_old (dt_work_buf.sm_old)
static uint8_t l_sm_oldn, l_sm_oldm, l_sm_oldrn, l_sm_oldr[4];
static freq_t l_sm_f0, l_sm_f1;
#define L_SM_X0 (L_SM_CX - L_SM_R)
#define L_SM_Y0 (L_SM_CY - L_SM_R)
static void l_sm_seg(const uint8_t *p, const uint8_t *q, pixel_t c) {       // two pixels thick
  int x0 = L_SM_X0 + p[0], y0 = L_SM_Y0 + p[1], dx = q[0] - p[0], dy = q[1] - p[1];
  int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = ax > ay ? ax : ay;
  for (int k = 0; k <= st; k++) l_fill(x0 + (st ? dx * k / st : 0), y0 + (st ? dy * k / st : 0), 2, 2, c);
}
#ifdef DT_LITE_SMITH
L_NOINLINE static void l_sm_wipe(int x, int y, int r) {
  l_bg(x - r, y - r, 2 * r + 1, 2 * r + 1);
  l_sm_grow(x, y);
}
#endif
L_NOINLINE static void l_smith_screen(void) {
  char b[24];
  int n = sweep_points;
  bool redraw = !l_live;
  l_title("SMITH CHART", l_s11_right(dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM"));
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  if (!L.have || n < 2) n = 0;
  if (dt_work_owner != DT_WORK_SMITH || l_sm_f0 != frequency0 || l_sm_f1 != frequency1) {
    l_sm_oldn = 0; l_sm_oldrn = 0; l_sm_f0 = frequency0; l_sm_f1 = frequency1; dt_work_owner = DT_WORK_SMITH;
  }
  if (!l_live) {                                    // a full redraw: everything, and nothing to wipe
    l_clr();
    l_sm_oldrn = 0;
    l_sm_box[0] = 0; l_sm_box[1] = 0; l_sm_box[2] = L_W; l_sm_box[3] = L_H;
  } else { l_sm_box[0] = L_W; l_sm_box[1] = L_H; l_sm_box[2] = -1; l_sm_box[3] = -1; }
  l_chart_hero(L.marker);
  // Wipe the parts of the old trace that moved, and remember the new one
  uint8_t om[2] = {0, 0}, os[2] = {0, 0}, orf[2] = {0, 0}, prev[2] = {0, 0}, cur[2];
  bool had = l_sm_oldn > 0, pmoved = false, had_rf = had && L.mk_ref >= 0 && L.mk_ref < l_sm_oldn;
  if (had) { om[0] = l_sm_old[l_sm_oldm][0]; om[1] = l_sm_old[l_sm_oldm][1]; os[0] = l_sm_old[0][0]; os[1] = l_sm_old[0][1]; }
  if (had_rf) { orf[0] = l_sm_old[L.mk_ref][0]; orf[1] = l_sm_old[L.mk_ref][1]; }
  for (int i = 0; i < n || i < l_sm_oldn; i++) {
    bool ho = i < l_sm_oldn, moved = true;
    cur[0] = ho ? l_sm_old[i][0] : 0; cur[1] = ho ? l_sm_old[i][1] : 0;
    if (i < n) {
      int x, y;
      l_sm_xy(i, &x, &y);
      x -= L_SM_X0; y -= L_SM_Y0;
      if (x < 0) x = 0; else if (x > 2 * L_SM_R) x = 2 * L_SM_R;
      if (y < 0) y = 0; else if (y > 2 * L_SM_R) y = 2 * L_SM_R;
      int ex = x - cur[0], ey = y - cur[1];
      moved = !ho || ex > 2 || ex < -2 || ey > 2 || ey < -2;
      if (moved) { l_sm_old[i][0] = (uint8_t)x; l_sm_old[i][1] = (uint8_t)y; }
    }
    if (ho && i > 0 && (moved || pmoved)) {
      if (l_live) {
        l_sm_seg(prev, cur, T->bg);
        l_sm_grow(L_SM_X0 + prev[0], L_SM_Y0 + prev[1]); l_sm_grow(L_SM_X0 + cur[0], L_SM_Y0 + cur[1]);
      }
      redraw = true;
    }
    if (!ho && i < n) redraw = true;
    prev[0] = cur[0]; prev[1] = cur[1]; pmoved = moved;
  }
  if (had && l_live && (n == 0 || l_sm_oldm != L.marker || om[0] != l_sm_old[L.marker][0] || om[1] != l_sm_old[L.marker][1])) {
    l_sm_wipe(L_SM_X0 + om[0], L_SM_Y0 + om[1], 3); redraw = true;
  }
  if (had_rf && l_live && (n == 0 || orf[0] != l_sm_old[L.mk_ref][0] || orf[1] != l_sm_old[L.mk_ref][1])) {
    l_sm_wipe(L_SM_X0 + orf[0], L_SM_Y0 + orf[1], 3); redraw = true;
  }
  if (had && l_live && (n == 0 || os[0] != l_sm_old[0][0] || os[1] != l_sm_old[0][1])) {
    l_sm_wipe(L_SM_X0 + os[0], L_SM_Y0 + os[1], 1); redraw = true;
  }
  if (l_live && redraw) {
    for (int k = 0; k < l_sm_oldrn; k++) l_sm_wipe(L_SM_X0 + l_sm_oldr[k], L_SM_CY, 2);
    l_sm_oldrn = 0;
  }
  l_sm_oldn = n; l_sm_oldm = L.marker;
  if (redraw) {
    // Grid: outer rim, R = 0.5 / 1 / 2 circles, X = +-1 arcs, resistance axis, center Z0 cross, and SWR 2:1
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R, T->border);
    l_sm_circle(L_SM_CX + L_SM_R / 3, L_SM_CY, L_SM_R * 2 / 3, T->rule);
    l_sm_circle(L_SM_CX + L_SM_R / 2, L_SM_CY, L_SM_R / 2, T->rule);
    l_sm_circle(L_SM_CX + L_SM_R * 2 / 3, L_SM_CY, L_SM_R / 3, T->rule);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY - L_SM_R, L_SM_R, T->rule);
    l_sm_circle(L_SM_CX + L_SM_R, L_SM_CY + L_SM_R, L_SM_R, T->rule);
    l_sm_circle(L_SM_CX, L_SM_CY, L_SM_R / 3, T->two_line);
    if (L_SM_CY >= l_sm_box[1] && L_SM_CY <= l_sm_box[3]) {
      int x0 = L_SM_CX - L_SM_R, x1 = L_SM_CX + L_SM_R;
      if (x0 < l_sm_box[0]) x0 = l_sm_box[0];
      if (x1 > l_sm_box[2] + 1) x1 = l_sm_box[2] + 1;
      if (x1 > x0) l_fill(x0, L_SM_CY, x1 - x0, 1, T->rule);
    }
    for (int d = -3; d <= 3; d++) {
      l_sm_dot(L_SM_CX + d, L_SM_CY, T->border);
      l_sm_dot(L_SM_CX, L_SM_CY + d, T->border);
    }
    if (!l_live) {
      l_t1(8, 70, T->two_line, "2:1");
      l_tc1(L_SM_CX, 70, T->muted, "+j");
      l_tr1(L_W - 8, 70, T->muted, (L_CFG_FLAGS & DT_FLAG_Z75) ? "Z0 75" OHM : "Z0 50" OHM);
      l_t1(8, 246, T->muted, "short");
      l_tc1(L_SM_CX, 246, T->muted, "-j");
      l_tr1(L_W - 8, 246, T->muted, "open");
      l_hline(260, T->rule);
      // Footer pills for Electrical Delay & Delta Marker (right side, Gamma readout on left)
      if (dt_edelay_ps) {
        if (dt_edelay_ps >= 1000) plot_printf(b, sizeof b, "%.1fn", ARG_F(dt_edelay_ps * 1e-3f));
        else plot_printf(b, sizeof b, "%dp", (int)dt_edelay_ps);
      } else strcpy(b, "DLY");
      l_pill(148, 263, 46, 16, b, dt_edelay_ps != 0);
      l_pill(198, 263, 34, 16, "dM", L.mk_ref >= 0);
    }
  }
  if (n) {
    if (redraw) {
      for (int i = 1; i < n; i++) l_sm_seg(l_sm_old[i - 1], l_sm_old[i], T->trace_color);
      // X = 0 resonance crossing hollow rings along real axis (upstream a412ecd)
      float rx[4];
      int nr = l_res_find(rx, NULL, 4);
      l_sm_oldrn = 0;
      for (int k = 0; k < nr; k++) {
        int cx = L_SM_CX + (int)(rx[k] * (float)(L_SM_R - 1));
        if (cx >= L_SM_CX - L_SM_R + 2 && cx <= L_SM_CX + L_SM_R - 2) {
          l_frame(cx - 2, L_SM_CY - 2, 5, 5, 1, T->two_line);
          l_sm_oldr[l_sm_oldrn++] = (uint8_t)(cx - L_SM_X0);
        }
      }
      l_fill(L_SM_X0 + l_sm_old[0][0] - 1, L_SM_Y0 + l_sm_old[0][1] - 1, 3, 3, T->muted);
      if (L.mk_ref >= 0 && L.mk_ref < n)
        l_frame(L_SM_X0 + l_sm_old[L.mk_ref][0] - 3, L_SM_Y0 + l_sm_old[L.mk_ref][1] - 3, 7, 7, 1, T->muted);
      int mx = L_SM_X0 + l_sm_old[L.marker][0], my = L_SM_Y0 + l_sm_old[L.marker][1];
      l_fill(mx - 3, my - 3, 7, 7, T->strong);
      l_bg(mx - 1, my - 1, 3, 3);
    }
    // Live complex reflection vector Gamma readout (|G| & angle) on left of footer
    float gr, gi, rv, xv;
    dt_point(L.marker, &gr, &gi, &rv, &xv);
    float mag = vna_sqrtf(gr * gr + gi * gi);
    float ang = vna_atan2f_deg(gi, gr);
    if (mag > 9.99f) mag = 9.99f;
    plot_printf(b, sizeof b, "|G|%.2f %+.0f" DEG, ARG_F(mag), ARG_F(ang));
    l_tf4(L_XY(8, 265), L_TF(0, 1, 136, 0), T->strong, b);
  }
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "CHART");
}

//------------------------------------------------------------------------------
// R + jX Chart (uses unified l_plot + X=0 resonance rings + DLY & dM pills)
//------------------------------------------------------------------------------
L_NOINLINE static void l_rx_screen(void) {
  char b[24];
  l_title("R + jX CHART", l_s11_right(dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM"));
  if (!l_live) l_clr();
  int n = sweep_points;
  l_clamp_mk(n);
  l_chart_hero(L.marker);
  int gx = 10, gy = 72, gw = L_W - 20, gh = 188;
  int mid = gy + gh / 2, q1 = gy + gh / 4, q3 = gy + gh * 3 / 4;
  int bx0, bx1;
  l_band_span(gx, gw, &bx0, &bx1);
  pixel_t col_r = T->strong;
  pixel_t col_x = (T->accent != T->strong) ? T->accent : T->muted;
  static const uint16_t scales[] = {25, 50, 100, 200, 500, 1000, 2000, 5000};
  float s = 100.0f;
  freq_t rf[4];
  int nr = 0;
  if (L.have && n > 1) {
    float mx = 10.0f;
    for (int i = 0; i < n; i++) {
      float gr, gi, r, x;
      dt_point(i, &gr, &gi, &r, &x);
      float ar = r < 0 ? -r : r, ax = x < 0 ? -x : x;
      if (ar < 1e5f && ar > mx) mx = ar;
      if (ax < 1e5f && ax > mx) mx = ax;
    }
    s = 5000.0f;
    for (unsigned k = 0; k < sizeof scales / sizeof scales[0]; k++) if (mx <= scales[k]) { s = scales[k]; break; }
    uint8_t *yr = dt_work_buf.scratch, *yx = dt_work_buf.scratch + SWEEP_POINTS_MAX;
    dt_work_owner = DT_WORK_PLOT;
    for (int i = 0; i < n; i++) {
      float gr, gi, r, x;
      dt_point(i, &gr, &gi, &r, &x);
      yr[i] = l_q254((r + s) / (2.0f * s));
      yx[i] = l_q254((x + s) / (2.0f * s));
    }
    const int16_t grid[3] = { (int16_t)q1, (int16_t)mid, (int16_t)q3 };
    const pixel_t gcol[3] = { T->rule, T->border, T->rule };
    int mkx = l_mkx(gx, gw, n, L.marker);
    int refx = (L.mk_ref >= 0 && L.mk_ref < n) ? l_mkx(gx, gw, n, L.mk_ref) : -1;
    l_plot_t p = { gx + 1, gy + 1, gw - 2, gh - 2, n, yr, yx, grid, gcol, 3, -1, bx0, bx1, mkx, refx, -1,
                   col_r, col_x, T->muted, 0 };
    l_plot(&p);
    // Draw X = 0 resonance hollow rings on the X = 0 axis (upstream a412ecd)
    nr = l_res_find(NULL, rf, 4);
    for (int k = 0; k < nr; k++) {
      int rxp = l_freq_x(gx + 1, gw - 2, rf[k]);
      l_frame(rxp - 2, mid - 2, 5, 5, 1, T->two_line);
    }
  } else if (!l_live) {
    l_fill(gx + 1, q1, gw - 2, 1, T->rule);
    l_fill(gx + 1, mid, gw - 2, 1, T->border);
    l_fill(gx + 1, q3, gw - 2, 1, T->rule);
  }
  l_scope_fr(gx, gy, gw, gh);
  {
    pixel_t rbg = (bx1 > bx0 && gx + gw - 16 >= bx0 && gx + gw - 16 <= bx1) ? T->band_fill : T->bg;
    plot_printf(b, sizeof b, "+%u " OHM, (unsigned)s);
    l_text(gx + gw - 4, gy + 4, 2, 1, T->muted, rbg, b);
    l_text(gx + gw - 4, mid - 12, 2, 1, T->muted, rbg, "0");
    b[0] = '-';
    l_text(gx + gw - 4, gy + gh - 14, 2, 1, T->muted, rbg, b);
    int ly = gy + gh - 15;
    pixel_t lbg = (bx1 > bx0 && gx + 14 >= bx0 && gx + 14 <= bx1) ? T->band_fill : T->bg;
    l_fill(gx + 4, ly + 4, 8, 3, col_r);
    l_text(gx + 15, ly, 0, 1, col_r, lbg, "R");
    l_fill(gx + 26, ly + 4, 8, 3, col_x);
    l_text(gx + 37, ly, 0, 1, col_x, lbg, "X");
    if (nr > 0) {
      // Nearest X=0 resonance frequency right above legend
      freq_t mf = getFrequency(L.marker), bestf = rf[0], bd = mf > rf[0] ? mf - rf[0] : rf[0] - mf;
      for (int k = 1; k < nr; k++) {
        freq_t d = mf > rf[k] ? mf - rf[k] : rf[k] - mf;
        if (d < bd) { bd = d; bestf = rf[k]; }
      }
      plot_printf(b, sizeof b, "X=0 %.3f", ARG_F((float)bestf / 1e6f));
      l_text(gx + 4, gy + 4, 0, 1, T->two_line, lbg, b);
    }
  }
  if (!l_live && frequency1 > frequency0) {
    l_mhz_ends(gx, gy + gh + 4, gw);
    l_pill(78, gy + gh + 2, 42, 16, dt_edelay_ps ? "DLY*" : "DLY", dt_edelay_ps != 0);
    l_pill(124, gy + gh + 2, 34, 16, "dM", L.mk_ref >= 0);
  }
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "CHART");
}

//------------------------------------------------------------------------------
// Shared strip-by-strip dB / Phase curve renderer (calls unified l_plot!)
// mode: 0=LogMag S11, 1=S21 Mag (with optional peak-hold ghost), 2=S21 Phase +/-180
L_NOINLINE static void l_db_curve(int gx, int gy, int gw, int gh, float db_min, float dash_db,
                                  int bx0, int bx1, int mkx, uint8_t mode) {
  int n = sweep_points;
  if (n < 2) return;
  int16_t grid[6]; pixel_t gcol[6];
  for (int k = 0; k < 5; k++) { grid[k] = (int16_t)(gy + 1 + k * (gh - 3) / 4); gcol[k] = T->rule; }
  int dash_y = mode == 2 ? grid[2] : gy + 1 + (int)((-dash_db) / (-db_min) * (gh - 3));
  int ng = 5;
  if (mode == 2) gcol[2] = T->two_line;
  else { grid[5] = (int16_t)dash_y; gcol[5] = T->two_line; ng = 6; }
  uint8_t *y1 = dt_work_buf.scratch, *y2 = dt_work_buf.scratch + SWEEP_POINTS_MAX;
  dt_work_owner = DT_WORK_PLOT;
  bool ghost = (mode == 1 && L.view == LV_S21 && l_ghost_ok_k(1));
  for (int i = 0; i < n; i++) {
    if (mode == 2) {
      y1[i] = l_q254((l_s21_phase_deg(i) + 180.0f) / 360.0f);
    } else {
      float db = mode == 1 ? l_s21_db(i) : l_s11_db(i);
      y1[i] = l_q254((db - db_min) / (-db_min));
      if (ghost && l_ghost[i]) y2[i] = (uint8_t)(l_ghost[i] - 1);
      else y2[i] = 255;
    }
  }
  int refx = ((L.view == LV_LOGMAG || L.view == LV_S21) && L.mk_ref >= 0 && L.mk_ref < n)
             ? l_mkx(gx - 1, gw + 2, n, L.mk_ref) : -1;
  l_plot_t p = { gx, gy, gw, gh, n, y1, ghost ? y2 : NULL, grid, gcol, ng, dash_y, bx0, bx1, mkx, refx, -1,
                 T->trace_color, T->muted, T->muted, mode == 2 ? 1 : 0 };
  l_plot(&p);
}

// Shared framed dB/Phase scope panel (used by LogMag, S21, Choke, Xtal -> eliminates 4x boilerplate!)
L_NOINLINE static void l_db_panel(int gx, int gy, int gw, int gh, const char *const *lbl,
                                  float db_min, float dash_db, uint8_t mode, int mk, bool band_shade) {
  int n = sweep_points;
  if (!l_live && lbl) {
    for (int k = 0; k < 5; k++)
      l_tr1(gx - 3, gy + 1 + k * (gh - 3) / 4 - 5, ((mode == 2 && k == 2) || (mode == 0 && k == 1)) ? T->two_line : T->muted, lbl[k]);
  }
  int bx0 = -1, bx1 = -1;
  if (band_shade) l_band_span(gx, gw, &bx0, &bx1);
  if (L.have && n > 1) {
    l_db_curve(gx + 1, gy + 1, gw - 2, gh - 2, db_min, dash_db, bx0, bx1, l_mkx(gx, gw, n, mk), mode);
  } else if (!l_live) {
    for (int k = 0; k < 5; k++) l_fill(gx + 1, gy + 2 + k * (gh - 5) / 4, gw - 2, 1, T->rule);
  }
  l_scope_fr(gx, gy, gw, gh);
}
static const char *const l_db60_lbl[5] = {"0", "-15", "-30", "-45", "-60"};

//------------------------------------------------------------------------------
// Return Loss (S11 LogMag dB, 0 to -40 dB)
//------------------------------------------------------------------------------
L_NOINLINE static void l_logmag_screen(void) {
  static const char *const lbl[5] = {"0", "-10", "-20", "-30", "-40"};
  l_title("LOGMAG S11", l_s11_right(dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM"));
  if (!l_live) l_clr();
  l_clamp_mk(sweep_points);
  l_chart_hero(L.marker);
  l_db_panel(26, 72, L_W - 34, 188, lbl, -40.0f, -10.0f, 0, L.marker, true);
  if (!l_live && frequency1 > frequency0) {
    l_mhz_ends(26, 264, L_W - 34);
    l_pill(86, 262, 42, 16, "MIN", false);
    l_pill(132, 262, 36, 16, "dM", L.mk_ref >= 0);
  }
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "CHART");
}

//------------------------------------------------------------------------------
// PORT 2 (S21) Through / Auto Filter Topology / Peak-Hold Envelope / Complex Phase
//------------------------------------------------------------------------------
L_NOINLINE static void l_s21_screen(void) {
  static const char *const plbl[5] = {"+180", "+90", "0", "-90", "-180"};
  char b[32];
  bool phs = L.s21_phase != 0;
  int n = sweep_points;
  uint8_t mode = (L.have && n >= 2) ? 1 : 0;
  if (mode != L.mode) l_live = false;
  L.mode = mode;
  l_title(phs ? "S21 PHASE" : "S21 THROUGH", dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM");
  if (!l_live) { l_clr(); l_hero(48); }
  l_clamp_mk(n);
  if (!mode) {
    l_tf4(L_XY(8, L_BAR_H + 5),       L_TF(0, 2, 134, 1), T->muted, "Sweeping...");
    l_tf4(L_XY(L_W - 8, L_BAR_H + 5), L_TF(2, 2, 86, 1),  T->muted, "-");
    l_tf4(L_XY(8, L_BAR_H + 28),      L_TF(0, 1, L_W - 16, 1), T->muted, "Connect PORT 1 -> PORT 2");
  } else {
    int pki = 0; float pk = -999.0f, bw = 0.0f, qv = 0.0f;
    l_s21_bw_q(&pki, &pk, &bw, &qv);
    float db = l_s21_db(L.marker);
    freq_t mf = getFrequency(L.marker);
    l_fmt_mhz(b, sizeof b, mf);
    l_tf4(L_XY(8, L_BAR_H + 5), L_TF(0, 2, 134, 1), T->strong, b);
    if (phs) {
      plot_printf(b, sizeof b, "%+.1f", ARG_F(l_s21_phase_deg(L.marker)));
      l_tf4(L_XY(L_W - 15, L_BAR_H + 5), L_TF(2, 2, 79, 1), T->accent_text, b);
      l_tp1(L_W - 13, L_BAR_H + 5, T->accent_text, DEG);
    } else {
      plot_printf(b, sizeof b, "%.1f dB", ARG_F(db));
      l_tf4(L_XY(L_W - 8, L_BAR_H + 5), L_TF(2, 2, 86, 1), db >= -3.0f ? T->good : db >= -20.0f ? T->text : T->warn, b);
    }
    if (L.mk_ref >= 0 && L.mk_ref < n) {
      l_fmt_df(b, sizeof b, (int32_t)mf - (int32_t)getFrequency(L.mk_ref));
      l_tf4(L_XY(8, L_BAR_H + 28), L_TF(0, 1, 118, 1), T->accent_text, b);
      if (phs) plot_printf(b, sizeof b, "dP %+.1f" DEG, ARG_F(l_s21_phase_deg(L.marker) - l_s21_phase_deg(L.mk_ref)));
      else     plot_printf(b, sizeof b, "dB %+.1f", ARG_F(db - l_s21_db(L.mk_ref)));
      l_tf4(L_XY(L_W - 8, L_BAR_H + 28), L_TF(2, 1, 100, 1), T->strong, b);
    } else {
      if (phs) plot_printf(b, sizeof b, "S21 %.1f dB", ARG_F(db));
      else if (bw > 0.0f) plot_printf(b, sizeof b, bw >= 1e6f ? "BP %.2fM Q%.0f" : "BP %.0fk Q%.0f", ARG_F(bw >= 1e6f ? bw / 1e6f : bw / 1e3f), ARG_F(qv));
      else if (pk - l_s21_min_db >= 6.0f && l_s21_db(0) > l_s21_min_db + 6.0f && l_s21_db(n - 1) > l_s21_min_db + 6.0f && l_s21_min_i > 1 && l_s21_min_i < n - 2)
        plot_printf(b, sizeof b, "NOTCH %.2fM", ARG_F((float)getFrequency(l_s21_min_i) / 1e6f));
      else if (l_s21_fc_hi && !l_s21_fc_lo) plot_printf(b, sizeof b, "LPF Fc %.2fM", ARG_F((float)l_s21_fc_hi / 1e6f));
      else if (l_s21_fc_lo && !l_s21_fc_hi) plot_printf(b, sizeof b, "HPF Fc %.2fM", ARG_F((float)l_s21_fc_lo / 1e6f));
      else plot_printf(b, sizeof b, "Peak %.1f dB", ARG_F(pk));
      l_tf4(L_XY(8, L_BAR_H + 28), L_TF(0, 1, 134, 1), T->text, b);
      bool ref = l_s21_ref_valid();
      l_tf4(L_XY(L_W - 8, L_BAR_H + 28), L_TF(2, 1, 86, 1), ref ? T->good : T->muted, ref ? (phs ? "THRU 0" DEG : "THRU 0 dB") : "RAW");
    }
  }
  int gx = phs ? 30 : 26;
  l_db_panel(gx, 72, L_W - gx - 8, 188, phs ? plbl : l_db60_lbl, -60.0f, -3.0f, phs ? 2 : 1, L.marker, true);
  if (!l_live && frequency1 > frequency0) {
    l_mhz_ends(gx, 264, L_W - gx - 8);
    const char *hl = !l_ghost_ok_k(1) ? "HOLD" : L.ghost_env ? "CLR" : "ENV";
    l_pill(72,  262, 40, 16, phs ? "PEAK" : hl, !phs && l_ghost_ok_k(1));
    l_pill(115, 262, 34, 16, phs ? "MAG" : "PHS", phs);
    l_pill(152, 262, 32, 16, "dM", L.mk_ref >= 0);
  }
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "THRU");
}

//------------------------------------------------------------------------------
// Custom Frequency Span (type arbitrary Start / Stop MHz, sweep on any chart)
//------------------------------------------------------------------------------
L_NOINLINE static void l_custom_screen(void) {
  char b[36];
  l_custom_init();
  l_title0("CUSTOM SWEEP");
  l_clr();
  l_hero(52);
  plot_printf(b, sizeof b, "%.3f " NDASH " %.3f MHz", ARG_F(L.cust_f0 / 1e6f), ARG_F(L.cust_f1 / 1e6f));
  if (l_width_f(&dt_font_big, b) <= L_W - 20) l_tp2(10, L_BAR_H + 6, T->strong, b);
  else l_tp1(10, L_BAR_H + 10, T->strong, b);
  freq_t sp = L.cust_f1 > L.cust_f0 ? L.cust_f1 - L.cust_f0 : 0;
  if (sp >= 1000000) plot_printf(b, sizeof b, "SPAN %.2f MHz", ARG_F(sp / 1e6f));
  else               plot_printf(b, sizeof b, "SPAN %u kHz", (unsigned)(sp / 1000));
  l_tp1(10, L_BAR_H + 32, T->muted, b);
  // START & STOP tappable Flipper input boxes
  l_t1(10, 82, T->muted, "START FREQUENCY (TAP)");
  l_card(8, 96, L_W - 16, 26, 2);
  l_fmt_mhz(b, sizeof b, L.cust_f0);
  l_t2(18, 100, T->strong, b);
  l_t1(10, 130, T->muted, "STOP FREQUENCY (TAP)");
  l_card(8, 144, L_W - 16, 26, 2);
  l_fmt_mhz(b, sizeof b, L.cust_f1);
  l_t2(18, 148, T->strong, b);
  int cs = dt_cal_slot_for(L.cust_f0, L.cust_f1);
  const char *cn = "None (uncalibrated)";
  if (cs >= 0) {
    cn = "Calibrated";
    for (int k = 0; k < L_CAL_PRESETS; k++) if (l_cal_ranges[k].slot == cs) cn = l_cal_ranges[k].name;
  }
  l_row(180, "CAL SLOT", cn, cs >= 0 ? T->good : T->warn);
  // Quick presets (y = 208..264)
  l_t1(10, 204, T->muted, "QUICK PRESETS (TAP)");
  l_pill(10,  220, 70, 24, "HF 1-30",  false);
  l_pill(85,  220, 70, 24, "FM 88-108", false);
  l_pill(160, 220, 70, 24, "VU 50-470", false);
  l_lines(10, 252, T->muted, 13, L.cust_from == LV_XTAL ? "XTAL sweeps on this span." : "SWEEP opens SWR/Smith/R+jX.");
  l_keys_m("S21", "CHECK", L.cust_from == LV_XTAL ? "XTAL" : "SWEEP");
}

//------------------------------------------------------------------------------
// L-Match & Coax Stub-Match Calculator (50 or 75 ohm)
//------------------------------------------------------------------------------
L_NOINLINE static void l_card2(int y, bool hi, const char *hdr, const char *sub, const char *l1, const char *l2) {
  l_card(8, y, L_W - 16, 76, hi ? 4 : 1);
  l_tp1(16, y + 6, hi ? T->accent_text : T->strong, hdr);
  l_tp1(16, y + 21, T->muted, sub);
  l_tp2(16, y + 36, T->strong, l1);
  if (l2) l_tp2(16, y + 55, T->text, l2);
}
L_NOINLINE static void l_match_card(int y, const char *title, bool hi, const char *topo,
                                    const char *c1_lbl, float x1, const char *c2_lbl, float x2) {
  char b1[28], b2[28], v[20];
  l_fmt_lc(v, sizeof v, L.match_f, x1);
  plot_printf(b1, sizeof b1, "%s: %s", c1_lbl, v);
  if (c2_lbl) { l_fmt_lc(v, sizeof v, L.match_f, x2); plot_printf(b2, sizeof b2, "%s: %s", c2_lbl, v); }
  l_card2(y, hi, title, topo, b1, c2_lbl ? b2 : NULL);
}
L_NOINLINE static float l_atan_wl(float y, float x) {
  float a = vna_atan2f(y, x);
  if (a < 0.0f) a += VNA_PI;
  return a * (1.0f / (2.0f * VNA_PI));
}
L_NOINLINE static void l_match_screen(void) {
  char b[36], l1[28], l2[28];
  float z0 = dt_port_z();
  bool stub = L.match_stub != 0;
  l_title(stub ? "STUB MATCH" : "L-MATCH CALC", z0 > 60.0f ? "75 " OHM : "50 " OHM);
  l_clr();
  l_hero(54);
  l_fmt_mhz(b, sizeof b, L.match_f);
  l_tp2(10, L_BAR_H + 5, T->strong, b);
  plot_printf(b, sizeof b, "-> %.0f " OHM, ARG_F(z0));
  l_text(L_W - 10, L_BAR_H + 5, 2, 2, T->accent_text, T->panel, b);
  l_fmt_z(b, sizeof b, "Load ", L.match_r, L.match_x);
  l_tp1(10, L_BAR_H + 32, T->text, b);
  float r = L.match_r, x = L.match_x;
  if (!(r > 0.5f && r < 10000.0f) || vna_isinff(r) || vna_isinff(x)) {
    l_warn_icon(20, 96, 16, T->warn, T->bg);
    l_t2(38, 94, T->warn, "Load out of range");
    l_t1(10, 124, T->muted, "Measure first, then tap Z.");
  } else if (r > z0 - 2.0f && r < z0 + 2.0f && x > -1.0f && x < 1.0f) {
    l_check(14, 96, 18, 3, T->good);
    l_t2(42, 94, T->good, "Already matched!");
  } else if (stub) {
    float d2 = r * r + x * x, g = r * z0 / d2, bl = -x * z0 / d2;
    float t1 = -0.5f * bl, t2 = t1;
    if (g < 0.999f || g > 1.001f) {
      float rad = vna_sqrtf(g * ((1.0f - g) * (1.0f - g) + bl * bl));
      t1 = (bl + rad) / (g - 1.0f); t2 = (bl - rad) / (g - 1.0f);
    }
    float w1 = l_atan_wl(t1, 1.0f), w2 = l_atan_wl(t2, 1.0f);
    float t = w1 <= w2 ? t1 : t2, d_wl = w1 <= w2 ? w1 : w2;
    float bs = -(g * g * t - (1.0f - t * bl) * (bl + t)) / (g * g + (bl + t) * (bl + t));
    bool met = (L_CFG_FLAGS & L_FLAG_METRES) != 0;
    float sc = 299792458.0f * l_cur_vf() / (float)(L.match_f ? L.match_f : 14200000) * (met ? 1.0f : 3.28084f);
    const char *un = met ? "m" : "ft";
    plot_printf(b, sizeof b, "VF %.2f (%.3f wl)", ARG_F(l_cur_vf()), ARG_F(d_wl));
    plot_printf(l1, sizeof l1, "d = %.2f %s", ARG_F(d_wl * sc), un);
    l_card2(82, true, "TAP FROM LOAD", b, l1, NULL);
    plot_printf(l1, sizeof l1, "OPEN: %.2f %s", ARG_F(l_atan_wl(bs, 1.0f) * sc), un);
    plot_printf(l2, sizeof l2, "SHORT: %.2f %s", ARG_F(l_atan_wl(-1.0f, bs) * sc), un);
    l_card2(168, false, "SHUNT COAX STUB", "Open or short end", l1, l2);
  } else if (r > z0 - 2.0f && r < z0 + 2.0f) {
    l_match_card(84, "CANCEL X", true, "Ant -> Ser -> Rig", "Series", -x, NULL, 0);
  } else {
    float s1, p1, s2, p2;
    const char *topo;
    if (r < z0) {
      float q = vna_sqrtf(z0 / r - 1.0f);
      topo = "Ant -> Ser -> Sh -> Rig";
      s1 = q * r - x; p1 = -z0 / q; s2 = -q * r - x; p2 = z0 / q;
    } else {
      float d = l_mag2(r, x), rp = d / r, bl = -x / d, q = vna_sqrtf(rp / z0 - 1.0f);
      float b1 = q / rp - bl, b2 = -q / rp - bl;
      topo = "Ant -> Sh -> Ser -> Rig";
      s1 = q * z0;  p1 = (b1 > 1e-7f || b1 < -1e-7f) ? -1.0f / b1 : 0.0f;
      s2 = -q * z0; p2 = (b2 > 1e-7f || b2 < -1e-7f) ? -1.0f / b2 : 0.0f;
    }
    l_match_card(82,  "LOW-PASS",  true,  topo, "Ser", s1, "Sh", p1);
    l_match_card(168, "HIGH-PASS", false, topo, "Ser", s2, "Sh", p2);
  }
  l_keys("BACK", z0 > 60.0f ? "50 " OHM : "75 " OHM, stub ? "L-NET" : "STUB", "REFRESH");
}

//------------------------------------------------------------------------------
// Cable Check Per-Band Loss Table (160m .. LoRa 915, dB & % power kept)
//------------------------------------------------------------------------------
L_NOINLINE static void l_cable_loss_screen(void) {
  char b[16];
  l_title("COAX LOSS", l_vf_on() ? "Custom" : l_coax[L_CFG_COAX].name);
  l_clr();
  l_fp(0, L_BAR_H, L_W, 18);
  l_tp1(10, L_BAR_H + 3, T->muted, "BAND");
  l_tpr1(146, L_BAR_H + 3, T->muted, "LOSS");
  l_tpr1(L_W - 10, L_BAR_H + 3, T->muted, "KEPT");
  l_hline(L_BAR_H + 18, T->border);
  for (int i = 0; i < L_LOSS_TBL; i++) {
    int y = L_BAR_H + 20 + i * 19, d = L.cab_tbl[i];
    l_t1(10, y + 3, T->text, dt_bands[l_loss_bands[i]].name);
    pixel_t vc = d < 0 ? T->muted : d <= 100 ? T->good : d <= 300 ? T->text : T->warn;
    if (d >= 0) plot_printf(b, sizeof b, "%d.%d dB", d / 100, (d % 100) / 10); else strcpy(b, "-");
    l_tr1(146, y + 3, vc, b);
    if (d >= 0) plot_printf(b, sizeof b, "%d%%", l_db_kept_pct(d)); else strcpy(b, "no cal");
    l_tr1(L_W - 10, y + 3, vc, b);
    l_hline(y + 18, T->rule);
  }
  l_keys("BACK", NULL, NULL, NULL);
}

//------------------------------------------------------------------------------
// Quick Reference Card (SWR <-> RL <-> Power % + Dipole / 1/4-Wave Cut Lengths)
//------------------------------------------------------------------------------
L_NOINLINE static void l_ref_screen(void) {
  static const uint8_t swr10[9] = {11, 12, 13, 15, 20, 25, 30, 50, 100};
  char b[28];
  l_title0("QUICK REF");
  l_clr();
  l_fp(0, L_BAR_H, L_W, 17);
  l_tp1(10, L_BAR_H + 3, T->muted, "SWR");
  l_tpr1(106, L_BAR_H + 3, T->muted, "RL");
  l_tpr1(172, L_BAR_H + 3, T->muted, "FWD");
  l_tpr1(L_W - 10, L_BAR_H + 3, T->muted, "REFL");
  l_hline(L_BAR_H + 17, T->border);
  for (int i = 0; i < 9; i++) {
    int y = L_BAR_H + 18 + i * 19;
    float s = swr10[i] * 0.1f, fwd = l_fwd_pct(s);
    pixel_t c = l_swr_color(s);
    plot_printf(b, sizeof b, swr10[i] >= 100 ? "10:1" : "%d.%d:1", swr10[i] / 10, swr10[i] % 10);
    l_t1(10, y + 3, c, b);
    l_fmt_rl(b, sizeof b, "", s); l_tr1(106, y + 3, T->text, b);
    plot_printf(b, sizeof b, "%.1f%%", ARG_F(fwd)); l_tr1(172, y + 3, c, b);
    plot_printf(b, sizeof b, "%.1f%%", ARG_F(100.0f - fwd)); l_tr1(L_W - 10, y + 3, T->muted, b);
    l_hline(y + 18, T->rule);
  }
  freq_t f = dt_target_freq ? dt_target_freq : (frequency1 > frequency0 ? frequency0 / 2 + frequency1 / 2 : 14200000);
  float fm = (float)f / 1e6f, dip_ft = 468.0f / fm, dip_m = dip_ft / 3.28084f;
  l_card(8, 212, L_W - 16, 65, 4);
  plot_printf(b, sizeof b, "CUT @ %.3f MHz", ARG_F(fm));
  l_tp1(16, 216, T->accent_text, b);
  l_tp1(16, 231, T->muted, "1/2 Dipole");
  plot_printf(b, sizeof b, "%.1f ft (%.2f m)", ARG_F(dip_ft), ARG_F(dip_m));
  l_tpr1(L_W - 14, 231, T->strong, b);
  l_tp1(16, 246, T->muted, "1/4 Vert");
  plot_printf(b, sizeof b, "%.1f ft (%.2f m)", ARG_F(dip_ft * 0.5f), ARG_F(dip_m * 0.5f));
  l_tpr1(L_W - 14, 246, T->good, b);
  l_tp1(16, 261, T->muted, "VF 0.95 (468/f ft)");
  l_keys("BACK", NULL, NULL, NULL);
}

//------------------------------------------------------------------------------
// CW RF Signal Generator (50 kHz - 900 MHz on PORT 1 via Si5351)
//------------------------------------------------------------------------------
L_NOINLINE static void l_siggen_screen(void) {
  static const char *const st_lbl[L_TUNE_STEPS] = {"1 kHz", "10 kHz", "100 kHz", "1 MHz"};
  char b[32];
  l_title("SIGNAL GEN", L.sg_on ? "TX ON" : "OFF");
  l_clr();
  l_hero(60);
  l_tp1(12, L_BAR_H + 8, T->muted, "PORT 1 CW OUTPUT");
  l_text(12, L_BAR_H + 26, 0, 2, L.sg_on ? T->good : T->warn, T->panel, L.sg_on ? "TX ON" : "TX OFF");
  plot_printf(b, sizeof b, "%u mA", (unsigned)(2 + (L.sg_pwr & 3) * 2));
  l_text(L_W - 12, L_BAR_H + 28, 2, 2, L.sg_on ? T->accent_text : T->muted, T->panel, b);
  // Tappable Flipper frequency deck (y = 88..134)
  l_t1(10, 88, T->muted, "FREQUENCY (TAP)");
  l_card(8, 102, L_W - 16, 30, 2);
  l_fmt_mhz(b, sizeof b, L.sg_f);
  l_text(L_W / 2, 107, 1, 2, T->strong, T->bg, b);
  // Status rows (y = 140..204)
  l_row(140, "STEP", st_lbl[L.tune_step % L_TUNE_STEPS], T->accent_text);
  plot_printf(b, sizeof b, "%u mA (TAP)", (unsigned)(2 + (L.sg_pwr & 3) * 2));
  l_row(156, "DRIVE", b, T->accent_text);
  uint32_t thr = config._harmonic_freq_threshold ? config._harmonic_freq_threshold : 300000100U;
  uint32_t mul = L.sg_f <= thr ? 1 : L.sg_f <= thr * 3 ? 3 : L.sg_f <= thr * 5 ? 5 : L.sg_f <= thr * 7 ? 7 : 9;
  if (mul == 1) strcpy(b, "1x (fundamental)");
  else plot_printf(b, sizeof b, "%ux harmonic", (unsigned)mul);
  l_rowt(172, "MODE", b);
  l_rowt(188, "PORT", "PORT 1 (S11)");
  l_lines(10, 214, T->muted, 14, "CW ~0 dBm on PORT 1.\nJog=freq, push=TX.\nNo active TX!");
  l_keys_m("STEP", "PWR", L.sg_on ? "TX OFF" : "TX ON");
}

//------------------------------------------------------------------------------
// Thin wrapper around unified l_plot for LCR & TDR sparklines (eliminates duplicate DDA loop!)
L_NOINLINE static void l_y_curve(int gx, int gy, int gw, int gh, const uint8_t *ys, int n,
                                 int mid_y, pixel_t mid_c, int mk1, pixel_t c1, int mk2, pixel_t c2) {
  (void)c2;
  const int16_t grid[1] = { (int16_t)mid_y };
  const pixel_t gcol[1] = { mid_c };
  l_plot_t p = { gx, gy, gw, gh, n, ys, NULL, grid, gcol, 1, -1, -1, -1, mk2, mk1, -1,
                 T->trace_color, T->muted, c1, 0 };
  l_plot(&p);
}

// Shared waiting-for-sweep hero message (LCR, Xtal, Choke)
L_NOINLINE static void l_sweep_wait(const char *msg) {
  l_tf4(L_XY(12, L_BAR_H + 7),  L_TF(0, 1, L_W - 24, 1), T->muted, msg);
  l_tf4(L_XY(12, L_BAR_H + 24), L_TF(0, 2, L_W - 24, 1), T->muted, "Sweeping...");
}

//------------------------------------------------------------------------------
// LCR / Component & Self-Resonant Frequency (SRF) Meter (PORT 1)
//------------------------------------------------------------------------------
L_NOINLINE static void l_lcr_screen(void) {
  char b[32];
  int n = sweep_points;
  uint8_t mode = (L.have && n >= 2) ? 1 : 0;
  if (mode != L.mode) l_live = false;
  L.mode = mode;
  l_title("LCR / SRF", dt_band >= 0 ? dt_bands[dt_band].name : "CUSTOM");
  if (!l_live) { l_clr(); l_hero(56); }
  l_clamp_mk(n);
  freq_t f_srf = 0;
  int srf_i = l_lcr_find_srf(&f_srf);
  if (!mode) {
    l_sweep_wait("Connect part to PORT 1");
  } else {
    float gr, gi, r, x;
    dt_point(L.marker, &gr, &gi, &r, &x);
    freq_t mf = getFrequency(L.marker);
    plot_printf(b, sizeof b, "SERIES @ %.3f MHz", ARG_F((float)mf / 1e6f));
    l_tf4(L_XY(12, L_BAR_H + 8), L_TF(0, 1, 156, 1), T->muted, b);
    const char *kind = (x > 1.0f) ? "IND" : (x < -1.0f) ? "CAP" : "RES";
    l_tf4(L_XY(L_W - 12, L_BAR_H + 8), L_TF(2, 1, 44, 1), T->accent_text, kind);
    bool open = vna_isinff(r) || vna_isinff(x);
    if (open) strcpy(b, "OPEN");
    else if (x > -1.0f && x < 1.0f) plot_printf(b, sizeof b, "%.1f " OHM, ARG_F(r));
    else l_fmt_lc(b, sizeof b, mf, x);
    l_tf4(L_XY(12, L_BAR_H + 26), L_TF(0, 2, L_W - 24, 1), T->strong, b);
    static const char *const rl[5] = {"ESR (R)", "REACT (X)", "Q FACTOR", "|Z|", "PHASE"};
    float ax = x < 0.0f ? -x : x;
    for (int k = 0; k < 5; k++) {
      pixel_t vc = open ? T->muted : k == 2 ? T->good : T->text;
      if (open) strcpy(b, "-");
      else if (k == 0) plot_printf(b, sizeof b, "%.1f " OHM, ARG_F(r));
      else if (k == 1) plot_printf(b, sizeof b, "%+.1f " OHM, ARG_F(x));
      else if (k == 2) { if (ax < 1.0f) strcpy(b, "-"); else if (r > 0.05f && ax / r < 999.0f) plot_printf(b, sizeof b, "%.1f", ARG_F(ax / r)); else strcpy(b, ">999"); }
      else if (k == 3) plot_printf(b, sizeof b, "%.1f " OHM, ARG_F(vna_sqrtf(r * r + x * x)));
      else             plot_printf(b, sizeof b, "%+.1f" DEG, ARG_F(vna_atan2f_deg(x, r)));
      l_row(80 + k * 16, rl[k], b, vc);
    }
    if (f_srf) l_fmt_mhz(b, sizeof b, f_srf); else strcpy(b, "None");
    l_row(160, "SELF-RES (SRF)", b, f_srf ? T->accent_text : T->muted);
  }
  int gx = 10, gy = 182, gw = L_W - 20, gh = 76, mid = gy + gh / 2;
  if (L.have && n > 1) {
    float mx = 25.0f;
    uint8_t *ys = dt_work_buf.scratch;
    dt_work_owner = DT_WORK_LCR;
    for (int i = 0; i < n; i++) {
      float gr, gi, r, x; dt_point(i, &gr, &gi, &r, &x);
      if (!vna_isinff(x)) { float ax = x < 0 ? -x : x; if (ax > mx && ax < 5000.0f) mx = ax; }
    }
    for (int i = 0; i < n; i++) {
      float gr, gi, r, x; dt_point(i, &gr, &gi, &r, &x);
      if (x > mx) x = mx;
      if (x < -mx) x = -mx;
      ys[i] = (uint8_t)(127.0f + x / mx * 126.5f);
    }
    int mkx = gx + 1 + L.marker * (gw - 4) / (n - 1);
    int srfx = srf_i >= 0 ? gx + 1 + srf_i * (gw - 4) / (n - 1) : -1;
    l_y_curve(gx + 1, gy + 1, gw - 2, gh - 2, ys, n, mid, T->border, srfx, T->good, mkx, T->strong);
  } else if (!l_live) {
    l_fill(gx + 1, mid, gw - 2, 1, T->border);
  }
  l_scope_fr(gx, gy, gw, gh);
  l_mhz_axis(gx, gy + gh + 4, gw);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "SRF");
}

//------------------------------------------------------------------------------
// Visual Cable Fault Graph / TDR (Distance-to-Fault + Open/Short Polarity + Multi-Peak)
//------------------------------------------------------------------------------
L_NOINLINE static void l_tdr_screen(void) {
  char b[32];
  bool met = (L_CFG_FLAGS & L_FLAG_METRES) != 0;
  float u = met ? 1.0f : 3.28084f;
  const char *un = met ? "m" : "ft";
  plot_printf(b, sizeof b, "VF.%02d", (int)(l_cur_vf() * 100.0f + 0.5f));
  l_title("TDR FAULT", l_s11_right(b));
  if (!l_live) { l_clr(); l_hero(48); }
  int mk = L.marker;
  if (mk < 0) mk = 0;
  if (mk >= L_TDR_N) mk = L_TDR_N - 1;
  L.marker = (int16_t)mk;
  if (L.tdr_ok && dt_work_owner != DT_WORK_TDR) L.tdr_ok = 0;
  if (!L.tdr_ok) {
    l_tf4(L_XY(12, L_BAR_H + 7),  L_TF(0, 2, L_W - 24, 1), L.tdr_err ? T->warn : T->muted, L.tdr_err ? "No calibration" : "Press MEASURE");
    l_tf4(L_XY(12, L_BAR_H + 29), L_TF(0, 1, L_W - 24, 1), T->muted, L.tdr_err ? "Calibrate HF ALL or VHF/UHF first." : "Connect coax to PORT 1");
  } else {
    float dm = (float)mk * l_tdr_dmax / (float)(L_TDR_N - 1);
    int8_t sv = l_tdr[mk];
    float mag = (float)(sv < 0 ? -sv : sv) / 127.0f;
    plot_printf(b, sizeof b, "%.1f %s", ARG_F(dm * u), un);
    l_tf4(L_XY(12, L_BAR_H + 7), L_TF(0, 2, 120, 1), T->strong, b);
    plot_printf(b, sizeof b, "%c%.2f", sv < 0 ? '-' : '+', ARG_F(mag));
    l_tf4(L_XY(L_W - 12, L_BAR_H + 7), L_TF(2, 2, 92, 1), mag >= 0.4f ? T->warn : T->good, b);
    const char *pol = mag < 0.12f ? "FLAT" : sv < 0 ? "SHORT (-G)" : "OPEN (+G)";
    plot_printf(b, sizeof b, "Pk %.1f%s %s", ARG_F(l_tdr_pk_m * u), un, pol);
    l_tf4(L_XY(12, L_BAR_H + 29), L_TF(0, 1, L_W - 24, 1), sv < 0 && mag >= 0.12f ? T->warn : T->accent_text, b);
  }
  int gx = 24, gy = 72, gw = L_W - 32, gh = 186;
  if (!l_live) {
    l_tr1(gx - 3, gy - 3, T->muted, "1.0");
    l_tr1(gx - 3, gy + gh / 2 - 5, T->muted, "0.5");
    l_tr1(gx - 3, gy + gh - 9, T->muted, "0");
    l_t1(gx, gy + gh + 4, T->muted, "0");
    if (L.tdr_ok) {
      plot_printf(b, sizeof b, "%.0f%s", ARG_F(l_tdr_dmax * u), un);
      l_tr1(gx + gw, gy + gh + 4, T->muted, b);
    }
    l_pill(72, gy + gh + 2, 46, 16, "PEAK", false);
    plot_printf(b, sizeof b, "%dx", 1 << (L.tdr_zoom & 3));
    l_pill(122, gy + gh + 2, 44, 16, b, (L.tdr_zoom & 3) != 0);
  }
  if (L.tdr_ok) {
    // Copy unsigned magnitude into upper half of dt_work_buf.scratch (bytes 101..181: never clobbers l_tdr[0..80]!)
    uint8_t *ym = dt_work_buf.scratch + SWEEP_POINTS_MAX;
    for (int k = 0; k < L_TDR_N; k++) {
      int a = l_tdr[k] < 0 ? -l_tdr[k] : l_tdr[k];
      ym[k] = (uint8_t)(a * 2);
    }
    int mkx = gx + 1 + mk * (gw - 4) / (L_TDR_N - 1);
    int pkk = l_tdr_dmax > 0.01f ? (int)(l_tdr_pk_m / l_tdr_dmax * (L_TDR_N - 1) + 0.5f) : 0;
    int pkx = gx + 1 + pkk * (gw - 4) / (L_TDR_N - 1);
    l_y_curve(gx + 1, gy + 1, gw - 2, gh - 2, ym, L_TDR_N, gy + gh / 2, T->rule, pkx, T->warn, mkx, T->strong);
  } else if (!l_live) {
    l_fill(gx + 1, gy + gh / 2, gw - 2, 1, T->rule);
  }
  l_scope_fr(gx, gy, gw, gh);
  l_keys_m("COAX", met ? "FT" : "M", "MEASURE");
}

//------------------------------------------------------------------------------
// Quartz Crystal (Xtal) BVD Analyzer (Fs, Fp, IL, BW, Rm, Qu, Motional Lm & Cm)
//------------------------------------------------------------------------------
static void l_fmt_xtal_f(char *b, int n, freq_t f) {
  if (frequency1 > frequency0 && (frequency1 - frequency0) < 2000000U)
    plot_printf(b, n, "%.5f MHz", ARG_F((float)f / 1e6f));
  else
    l_fmt_mhz(b, n, f);
}
L_NOINLINE static void l_xtal_screen(void) {
  char b[32];
  int n = sweep_points, pki = 0, fpi = -1;
  uint8_t mode = (L.have && n >= 3) ? 1 : 0;
  if (mode != L.mode) l_live = false;
  L.mode = mode;
  l_title("XTAL ANALYZER", "BVD");
  if (!l_live) { l_clr(); l_hero(50); }
  float pk = -999.0f, bw = 0.0f, ql = 0.0f;
  bool fp_ok = false;
  if (!mode) {
    l_sweep_wait("Xtal PORT 1 -> PORT 2");
  } else {
    l_s21_bw_q(&pki, &pk, &bw, &ql);
    float dip = 99.0f;
    for (int i = pki + 1; i < n; i++) {
      float v = l_s21_db(i);
      if (v < dip) { dip = v; fpi = i; }
    }
    fp_ok = (fpi > pki && dip < pk - 3.0f);
    freq_t fs = getFrequency(pki);
    float il = pk < 0.0f ? -pk : 0.0f;
    // Hardware S21 port termination is always 50 ohm
    float rm = il < 40.0f ? 100.0f * (vna_expf(il * 0.11512925f) - 1.0f) : 9999.0f;
    if (rm < 0.0f) rm = 0.0f;
    float qu = (ql > 0.0f && rm > 0.1f && rm < 9999.0f) ? ql * (1.0f + 100.0f / rm) : ql;
    l_tf4(L_XY(12, L_BAR_H + 7), L_TF(0, 1, 128, 1), T->muted, "SERIES RES (Fs)");
    plot_printf(b, sizeof b, "IL %.1f dB", ARG_F(il));
    l_tf4(L_XY(L_W - 12, L_BAR_H + 7), L_TF(2, 1, 84, 1), il < 6.0f ? T->good : T->warn, b);
    l_fmt_xtal_f(b, sizeof b, fs);
    l_tf4(L_XY(12, L_BAR_H + 23), L_TF(0, 2, L_W - 24, 1), T->strong, b);
    if (fp_ok) l_fmt_xtal_f(b, sizeof b, getFrequency(fpi));
    else strcpy(b, "Not in span");
    l_row(74, "PARALLEL (Fp)", b, fp_ok ? T->warn : T->muted);
    if (bw > 0.0f) {
      if (bw >= 1e6f) plot_printf(b, sizeof b, "%.3f MHz", ARG_F(bw / 1e6f));
      else if (bw >= 1e3f) plot_printf(b, sizeof b, "%.2f kHz", ARG_F(bw / 1e3f));
      else plot_printf(b, sizeof b, "%.0f Hz", ARG_F(bw));
    } else strcpy(b, "-");
    l_rowt(90, "-3 dB BW", b);
    if (rm < 9999.0f && qu > 0.0f) plot_printf(b, sizeof b, "%.1f" OHM " / Q %.0f", ARG_F(rm), ARG_F(qu));
    else if (rm < 9999.0f)         plot_printf(b, sizeof b, "%.1f " OHM, ARG_F(rm));
    else strcpy(b, "HIGH");
    l_row(106, "Rm / Qu", b, qu > 0.0f ? T->good : T->text);
    // Full BVD Motional Inductance Lm = Qu * Rm / (2*pi*Fs) & Capacitance Cm = 1 / ((2*pi*Fs)^2 * Lm)
    if (qu > 0.0f && rm > 0.1f && rm < 9999.0f && fs > 10000U) {
      float w = 6.2831853f * (float)fs, lm = qu * rm / w, cm = 1.0f / (w * w * lm);
      bool ml = lm >= 1e-3f, pf = cm >= 1e-12f;
      plot_printf(b, sizeof b, ml ? (pf ? "%.1fmH / %.2fpF" : "%.1fmH / %.1ffF")
                                  : (pf ? "%.0fuH / %.2fpF" : "%.0fuH / %.1ffF"),
                  ARG_F(lm * (ml ? 1e3f : 1e6f)), ARG_F(cm * (pf ? 1e12f : 1e15f)));
      l_row(122, "BVD Lm / Cm", b, T->accent_text);
    } else {
      l_row(122, "BVD Lm / Cm", "-", T->muted);
    }
    bool ref = l_s21_ref_valid();
    l_row(138, "THRU REF", ref ? "THRU 0 dB" : "RAW (press THRU)", ref ? T->good : T->muted);
  }
  l_db_panel(10, 160, L_W - 20, 98, NULL, -60.0f, -3.0f, 1, pki, false);
  if (mode && fp_ok) {
    int fpx = l_mkx(10, L_W - 20, n, fpi);
    if (fpx >= 11 && fpx < L_W - 11) l_fill(fpx, 161, 1, 96, T->warn);
  }
  l_mhz_axis(10, 262, L_W - 20);
  l_keys_m("SPAN", "THRU", "ZOOM");
}

//------------------------------------------------------------------------------
// Common-Mode Choke / Balun Check (PORT 1 -> PORT 2 S21 dB & |Zcm| + PASS/OK/WEAK)
//------------------------------------------------------------------------------
L_NOINLINE static void l_choke_screen(void) {
  char b[28];
  int n = sweep_points;
  uint8_t mode = (L.have && n >= 2) ? 1 : 0;
  if (mode != L.mode) l_live = false;
  L.mode = mode;
  l_title("CHOKE CHECK", dt_band >= 0 ? dt_bands[dt_band].name : "S21");
  if (!l_live) { l_clr(); l_hero(50); }
  l_clamp_mk(n);
  if (!mode) {
    l_sweep_wait("Choke PORT 1 -> PORT 2");
  } else {
    float att = -l_s21_db(L.marker);
    if (att < 0.0f) att = 0.0f;
    float inv_m = att > 0.05f ? vna_expf(att * 0.11512925f) : 1.0f;
    float zcm;
    if (l_s21_ref_valid()) {
      float s, c;
      vna_sincosf(l_s21_phase_deg(L.marker) / 360.0f, &s, &c);
      float rc = 100.0f * (inv_m * c - 1.0f), xc = -100.0f * inv_m * s;
      zcm = vna_sqrtf(rc * rc + xc * xc);
    } else zcm = 100.0f * (inv_m - 1.0f);
    float min_att = 99.0f;
    for (int i = 0; i < n; i++) { float a = -l_s21_db(i); if (a < min_att) min_att = a < 0.0f ? 0.0f : a; }
    pixel_t tc = att >= 25.0f ? T->good : att >= 15.0f ? T->accent : T->warn;
    l_fmt_mhz(b, sizeof b, getFrequency(L.marker));
    l_tf4(L_XY(10, L_BAR_H + 5), L_TF(0, 1, 146, 1), T->muted, b);
    l_verdict(tc, att >= 25.0f ? "PASS" : att >= 15.0f ? "OK" : "WEAK");
    plot_printf(b, sizeof b, "%.1f dB", ARG_F(att));
    l_tf4(L_XY(10, L_BAR_H + 22), L_TF(0, 2, 146, 1), T->strong, b);
    plot_printf(b, sizeof b, zcm >= 1000.0f ? "%.2f k" OHM : "%.0f " OHM, ARG_F(zcm >= 1000.0f ? zcm * 1e-3f : zcm));
    l_row(74, "CHOKE |Zcm|", b, tc);
    plot_printf(b, sizeof b, "%.1f dB", ARG_F(min_att));
    l_row(90, "WORST SPAN", b, min_att >= 25.0f ? T->good : min_att >= 15.0f ? T->text : T->warn);
    bool ref = l_s21_ref_valid();
    l_row(106, "THRU REF", ref ? "THRU 0 dB" : "RAW", ref ? T->good : T->muted);
  }
  l_db_panel(26, 128, L_W - 34, 130, l_db60_lbl, -60.0f, -25.0f, 1, L.marker, true);
  l_mhz_axis(26, 262, L_W - 34);
  l_keys_m(L_KEY_DOWN, L_KEY_UP, "THRU");
}

//------------------------------------------------------------------------------
// Dynamic N-Element (2..10) Tape-Measure / PVC Antenna Designer & Build-Test-Tune
// Templates: 0=Yagi (PVC, N=2..10 DL6WU/NBS), 1=1/2 Dipole, 2=1/4 GP, 3=Moxon (PVC), 4=J-Pole
// Materials: 0=1" Tape (deq=12.7mm), 1=3/4" Tape (9.5mm), 2=Wire (1.6mm), 3=Tube (10mm)
//------------------------------------------------------------------------------
static const uint16_t l_des_deq10[4] = { 127, 95, 16, 100 };
static const uint16_t l_yagi_len[10] = { 508, 472, 442, 435, 429, 424, 420, 416, 413, 410 };
static const uint16_t l_yagi_spc[10] = {   0, 180,  75, 180, 215, 250, 280, 300, 315, 330 };
static const uint8_t  l_yagi_g10[9]  = {  55,  74,  86,  98, 110, 119, 127, 134, 141 };

L_NOINLINE static void l_des_init(void) {
  if (L.des_freq < 1800000U) L.des_freq = dt_band >= 0 ? dt_band_center(dt_band) : 146000000U;
  if (L.des_freq < 1800000U) L.des_freq = 146000000U;
  if (L.des_n < 2 || L.des_n > 10) L.des_n = 3;
}
L_NOINLINE static float l_des_scorr(float lam, uint8_t mat, float *d1_out) {
  float r = (l_des_deq10[mat & 3] * 1e-4f) / lam;
  if (r < 0.0005f) r = 0.0005f;
  if (r > 0.04f)   r = 0.04f;
  if (d1_out) {
    float d1 = 0.1f * vna_log10f_x_10(r);
    *d1_out = d1 < -4.0f ? -4.0f : d1 > -1.5f ? -1.5f : d1;
  }
  return 0.0024f * vna_log10f_x_10(r * 500.0f);
}
L_NOINLINE static void l_des_yagi_el(int k, int n, float lam, float sc, float *len_m, float *pos_m) {
  *len_m = (l_yagi_len[k] * 0.001f - (k == 0 ? 0.8f : k == 1 ? 1.0f : 1.3f) * sc) * lam;
  float pos = 0.0f;
  for (int i = 1; i <= k; i++)
    pos += ((n == 2 && i == 1) ? 150 : (n == 3 && i == 2) ? 200 : l_yagi_spc[i]) * 0.001f * lam;
  *pos_m = pos;
}
L_NOINLINE static void l_des_fmt_len(char *b, int n, float m) {
  if (L.des_cm) {
    float cm = m * 100.0f;
    if (cm >= 1000.0f) plot_printf(b, n, "%.2fm", ARG_F(m));
    else plot_printf(b, n, cm >= 10.0f ? "%.1fcm" : "%.0fmm", ARG_F(cm >= 10.0f ? cm : m * 1000.0f));
  } else {
    float in = m * 39.37008f;
    plot_printf(b, n, in >= 120.0f ? "%.1f'" : "%.1f\"", ARG_F(in >= 120.0f ? in / 12.0f : in));
  }
}
L_NOINLINE static void l_des_moxon(float lam, float d1, float mx[5]) {
  mx[0] = ((-0.00085714f * d1 - 0.00957143f) * d1 + 0.339857f) * lam;
  mx[1] = ((-0.00214286f * d1 - 0.02035714f) * d1 + 0.0082857f) * lam;
  mx[2] = (( 0.00180952f * d1 + 0.01780952f) * d1 + 0.0516429f) * lam;
  mx[3] = (  0.0010f * d1 + 0.0717857f) * lam;
  mx[4] = mx[1] + mx[2] + mx[3];
}
L_NOINLINE static void l_des_launch_test(void) {
  l_des_init();
  float lam = 299792458.0f / (float)L.des_freq, d1 = -2.5f;
  float sc = l_des_scorr(lam, L.des_mat, &d1);
  if (L.des_type == 0) { float p; l_des_yagi_el(1, L.des_n, lam, sc, &L.des_de_m, &p); }
  else if (L.des_type == 1 || L.des_type == 2) L.des_de_m = (0.478f - sc) * lam;
  else if (L.des_type == 3) { float mx[5]; l_des_moxon(lam, d1, mx); L.des_de_m = mx[0] + 2.0f * mx[1]; }
  else L.des_de_m = 0.5f * lam;
  int found = -1;
  for (int b = 0; b < DT_BAND_COUNT; b++)
    if (L.des_freq >= dt_band_lo(b) && L.des_freq <= dt_band_hi(b)) { found = b; break; }
  if (found >= 0) {
    l_open_band(found);
    L.des_active = 1;
    dt_target_freq = L.des_freq;
    l_go(LV_CHECK, 0);
  } else {
    freq_t half = L.des_freq / 10;
    if (half < 500000U) half = 500000U;
    L.cust_f0 = L.des_freq > half + 10000U ? L.des_freq - half : 10000U;
    L.cust_f1 = L.des_freq + half <= FREQUENCY_MAX ? L.des_freq + half : FREQUENCY_MAX;
    l_custom_launch(LV_CHECK);
    L.des_active = 1;
    dt_target_freq = L.des_freq;
  }
}
L_NOINLINE static void l_des_row(int y, pixel_t c0, const char *s0, pixel_t c1, const char *s1, pixel_t c2, const char *s2) {
  l_t1(10, y + 3, c0, s0);
  l_tr1(134, y + 3, c1, s1);
  l_tr1(L_W - 14, y + 3, c2, s2);
  l_hline(y + 17, T->rule);
}
L_NOINLINE static void l_ant_design_screen(void) {
  static const char *const t_nm[5] = { "YAGI PVC", "DIPOLE", "1/4 GP", "MOXON", "J-POLE" };
  static const char *const m_nm[4] = { "TAPE 1\"", "TAPE 3/4", "WIRE", "TUBE" };
  static const char *const s_sub[4] = { "Inv-V 50" OHM, "4x 45" DEG " -> 50" OHM, "Native 50" OHM, "1/2wl + 1/4 stub" };
  // Compact 4-template schematic geometry (x, y-88, w, h, col: 0=strong, 1=accent, 2=muted)
  static const uint8_t sch[4][15] = {
    { 28,22,86,3,1, 126,22,86,3,1, 118,24,4,16,2 }, // Dipole
    { 119,4,2,22,1, 86,28,32,2,0, 122,28,32,2,0 },  // 1/4 GP
    { 44,8,152,2,0, 44,36,72,2,1, 124,36,72,2,1 },  // Moxon (tips drawn below)
    { 24,14,188,2,0, 24,30,68,2,1, 24,14,2,18,0 },  // J-Pole
  };
  char b[32], v1[14], v2[14];
  l_des_init();
  uint8_t tp = L.des_type % 5, mat = L.des_mat & 3;
  float lam = 299792458.0f / (float)L.des_freq, d1 = -2.5f;
  float sc = l_des_scorr(lam, mat, &d1);
  l_title("ANT DESIGN", t_nm[tp]);
  l_clr();
  l_hero(44);
  l_fmt_mhz(b, sizeof b, L.des_freq);
  l_tp2(10, L_BAR_H + 3, T->strong, b);
  if (tp == 0) plot_printf(b, sizeof b, "~%d.%d dBi", l_yagi_g10[L.des_n - 2] / 10, l_yagi_g10[L.des_n - 2] % 10);
  else strcpy(b, tp == 3 ? "~5.8 dBi" : tp == 1 ? "~2.1 dBi" : "50 " OHM);
  l_text(L_W - 10, L_BAR_H + 5, 2, 1, T->good, T->panel, b);
  if (tp == 0) { l_des_fmt_len(v1, sizeof v1, 0.062f * lam); plot_printf(b, sizeof b, "PVC | Hairpin %s", v1); }
  else strcpy(b, s_sub[tp - 1]);
  l_tp1(10, L_BAR_H + 25, T->muted, b);
  // 3 Control Pills (y = 66..84)
  l_pill(8,   66, 72, 18, m_nm[mat], false);
  if (tp == 0) { plot_printf(b, sizeof b, "%u EL (+)", (unsigned)L.des_n); l_pill(84, 66, 72, 18, b, true); }
  else         l_pill(84, 66, 72, 18, t_nm[tp], true);
  l_pill(160, 66, 72, 18, L.des_cm ? "CM / MM" : "INCHES", false);
  // Schematic box (y = 88..134)
  l_card(8, 88, L_W - 16, 46, 1);
  float yl[10], yp[10];
  if (tp == 0) {
    for (int k = 0; k < L.des_n; k++) l_des_yagi_el(k, L.des_n, lam, sc, &yl[k], &yp[k]);
    float max_p = yp[L.des_n - 1] > 0.01f ? yp[L.des_n - 1] : 0.01f;
    l_fill(18, 106, 204, 2, T->muted);
    for (int k = 0; k < L.des_n; k++) {
      int ex = 22 + (int)(yp[k] / max_p * 194.0f);
      int eh = (int)(yl[k] / yl[0] * 30.0f);
      if (eh < 8) eh = 8;
      l_fill(ex - (k == 1 ? 1 : 0), 107 - eh / 2, k == 1 ? 3 : 2, eh, k == 1 ? T->accent : k == 0 ? T->strong : T->text);
      if (k == 1) l_fill(ex - 1, 106, 3, 2, T->panel);
    }
    l_des_fmt_len(v1, sizeof v1, yp[L.des_n - 1]);
    plot_printf(b, sizeof b, "BOOM %s", v1);
    l_tpr1(L_W - 14, 120, T->accent_text, b);
  } else {
    const uint8_t *q = sch[tp - 1];
    for (int j = 0; j < 15; j += 5)
      l_fill(q[j], 88 + q[j + 1], q[j + 2], q[j + 3], q[j + 4] == 1 ? T->accent : q[j + 4] == 2 ? T->muted : T->strong);
    if (tp == 3) {
      l_fill(44, 96, 2, 12, T->strong); l_fill(194, 96, 2, 12, T->strong);
      l_fill(44, 114, 2, 12, T->accent); l_fill(194, 114, 2, 12, T->accent);
    } else if (tp == 4) l_fill(44, 104, 2, 14, T->good);
  }
  // Cut & PVC Boom Table (y = 138..262)
  l_fp(0, 138, L_W, 15);
  l_tp1(10, 140, T->muted, tp == 0 ? "EL" : "PART");
  l_tpr1(134, 140, T->muted, "CUT LEN");
  l_tpr1(L_W - 14, 140, T->muted, tp == 0 ? "PVC MARK" : "NOTE");
  l_hline(153, T->border);
  const int vis = 6, rh = 18;
  if (tp == 0) {
    int total = L.des_n + 1, max_top = total > vis ? total - vis : 0;
    if (L.des_top > max_top) L.des_top = (uint8_t)max_top;
    for (int r = 0; r < vis && L.des_top + r < total; r++) {
      int k = L.des_top + r, y = 154 + r * rh;
      bool hp = k == L.des_n;
      if (hp) strcpy(b, "Hairpin");
      else if (k == 0) strcpy(b, "R (Ref)");
      else if (k == 1) strcpy(b, "DE (Drv)");
      else plot_printf(b, sizeof b, "D%d", k - 1);
      l_des_fmt_len(v1, sizeof v1, hp ? 0.062f * lam : yl[k]);
      char b2[18];
      if (hp) strcpy(b2, "50" OHM " beta");
      else { l_des_fmt_len(v2, sizeof v2, yp[k]); plot_printf(b2, sizeof b2, "@ %s", v2); }
      l_des_row(y, hp ? T->good : k == 1 ? T->accent_text : T->strong, b,
                   hp ? T->good : T->strong, v1, k == 1 ? T->accent_text : T->muted, b2);
    }
    if (total > vis) l_scrollbar(155, vis * rh - 2, L.des_top, vis, total);
  } else {
    // Table-driven non-Yagi templates (Dipole, 1/4 GP, J-Pole) + Cebik Moxon polynomial
    static const struct { const char *lbl, *nt; uint16_t k; uint8_t sc_m; } tbl[] = {
      // Dipole (0..2)
      {"Total", "tip-tip", 478, 2}, {"Leg x2", "per side", 239, 1}, {"Balun", "1/4 coax", 250, 4},
      // 1/4 GP (3..4)
      {"Radiator", "vert", 238, 1}, {"4x Rad", "45" DEG, 250, 0},
      // J-Pole (5..8)
      {"3/4 Long", "rad", 728, 2}, {"1/4 Stub", "short", 242, 0}, {"Space", "gap", 25, 0}, {"50" OHM " Tap", "bot", 26, 0},
    };
    static const char *const mx_l[5] = {"A Width", "B DE", "C Gap", "D Ref", "E Boom"};
    static const char *const mx_n[5] = {"bar", "x2", "tips", "x2", "PVC"};
    int nr = tp == 1 ? 3 : tp == 2 ? 2 : tp == 3 ? 5 : 4;
    int base = tp == 1 ? 0 : tp == 2 ? 3 : 5;
    float mx[5];
    if (tp == 3) l_des_moxon(lam, d1, mx);
    for (int k = 0; k < nr; k++) {
      float v = tp == 3 ? mx[k] : (tbl[base + k].sc_m == 4 ? tbl[base + k].k * 0.001f * lam * l_cur_vf()
                                 : (tbl[base + k].k * 0.001f - tbl[base + k].sc_m * 0.5f * sc) * lam);
      l_des_fmt_len(v1, sizeof v1, v);
      l_des_row(154 + k * rh, k == 0 ? T->accent_text : T->strong, tp == 3 ? mx_l[k] : tbl[base + k].lbl,
                T->strong, v1, T->muted, tp == 3 ? mx_n[k] : tbl[base + k].nt);
    }
  }
  l_t1(10, 266, T->muted, "Tap freq/pills. Press TEST.");
  l_keys_m("TYPE", tp == 0 ? "EL +" : "MAT", "TEST");
}
#endif

L_NOINLINE static void l_hf_screen(void) {
  char b[24];
#ifdef DT_LITE_SMITH
  bool vu = L.scan_vu != 0;
  l_title(vu ? "VHF/UHF SCAN" : "HF OVERVIEW", vu ? "V/U" : "HF");
  freq_t slo = vu ? L_VU_LO : L_HF_LO, shi = vu ? L_VU_HI : L_HF_HI;
  int cnt = l_scan_count();
#else
  l_title0("HF OVERVIEW");
  freq_t slo = L_HF_LO, shi = L_HF_HI;
  int cnt = L_HF_BANDS;
#endif
  if (!l_live) l_clr();
  if (!L.hf_ok) {
    l_warn_icon(20, 32, 16, T->warn, T->bg);
#ifdef DT_LITE_SMITH
    l_t2(38, 30, T->warn, vu ? "No VHF/UHF cal" : "No HF calibration");
    l_t1(10, 58, T->muted, vu ? "Calibrate VHF/UHF first." : "Calibrate HF ALL first.");
    l_keys_m(vu ? "HF" : "V/U", NULL, "CAL");
#else
    l_t2(38, 30, T->warn, "No HF calibration");
    l_t1(10, 58, T->muted, "Calibrate HF ALL first.");
    l_keys_m(NULL, NULL, "CAL");
#endif
    return;
  }
  int n = sweep_points;
  if (L.marker < 0) L.marker = 0;
  if (L.marker >= n) L.marker = n - 1;
  l_chart_hero(L.marker);
  int gx = L_CHART_X, gy = 72, gw = L_CHART_W, gh = 98;
  int16_t grid[4]; pixel_t gcol[4];
  l_swr_grid(gy, gh, grid, gcol);
  if (!l_live) {
    for (int k = 0; k < cnt; k++) {
      int bi = l_scan_band(k);
      int x0 = gx + 1 + (int)((float)(dt_band_lo(bi) - slo) / (float)(shi - slo) * (gw - 4));
      int x1 = gx + 1 + (int)((float)(dt_band_hi(bi) - slo) / (float)(shi - slo) * (gw - 4));
      l_fa(x0, gy + gh + 3, x1 - x0 + 2, 4);
    }
#ifdef DT_LITE_SMITH
    l_t1(gx, gy + gh + 9, T->muted, vu ? "45" : "1.5");
    l_tr1(gx + gw, gy + gh + 9, T->muted, vu ? "475 MHz" : "31 MHz");
#else
    l_t1(gx, gy + gh + 9, T->muted, "1.5");
    l_tr1(gx + gw, gy + gh + 9, T->muted, "31 MHz");
#endif
  }
  if (!L.have || n < 2) {
    for (int k = 0; k < 4; k++) l_fill(gx + 1, grid[k], gw - 2, 1, gcol[k]);
    l_fr1(gx, gy, gw, gh);
#ifdef DT_LITE_SMITH
    l_keys_m(vu ? "HF" : "V/U", NULL, "CHECK");
#else
    l_keys_m(NULL, NULL, "CHECK");
#endif
    return;
  }
  l_curve(gx + 1, gy + 1, gw - 2, gh - 2, 4.0f, grid, gcol, 4, grid[1], -1, -1, -1, gx + 1 + L.marker * (gw - 4) / (n - 1));
#ifdef DT_LITE_SMITH
  l_scope_fr(gx, gy, gw, gh);
#else
  l_fr1(gx, gy, gw, gh);
#endif
  // Best SWR in each band, two columns of five
  for (int k = 0; k < cnt; k++) {
    int bi = l_scan_band(k);
    int x = k < 5 ? 8 : 124, y = 198 + (k % 5) * 16;
    float s = l_hf_best(bi);
    l_t1(x, y, T->muted, dt_bands[bi].name);
    if (s < 10.0f) plot_printf(b, sizeof b, "%.1f", ARG_F(s)); else strcpy(b, "HIGH");
    l_tf4(L_XY(x + 104, y), L_TF(2, 1, 34, 0), s < 10.0f ? l_swr_color(s) : T->warn, b);
  }
#ifdef DT_LITE_SMITH
  l_keys_m(vu ? "HF" : "V/U", NULL, "CHECK");
#else
  l_keys_m(NULL, NULL, "CHECK");
#endif
}

L_NOINLINE static void l_cable_screen(void) {
  char b[32];
#ifdef DT_LITE_SMITH
  l_title("CABLE CHECK", l_s11_right(NULL));
#else
  l_title0("CABLE CHECK");
#endif
  l_clr();
  int ci = L_CFG_COAX;
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  bool sh = (L.cab.flags & DT_CABLE_SHORT) != 0;
  l_hero(86);
  l_tp1(10, L_BAR_H + 5, T->muted, (L.cab_done && sh) ? "DISTANCE TO SHORT" : "LENGTH");
  if (!L.cab_done) {
    l_tp2(10, L_BAR_H + 34, T->muted, "-");
  } else if (!(L.cab.flags & DT_CABLE_VALID) || (L.cab.flags & DT_CABLE_ALIAS)) {
    l_tp2(10, L_BAR_H + 26, T->warn, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long" : "No reading");
    l_tp1(10, L_BAR_H + 52, T->muted, (L.cab.flags & DT_CABLE_ALIAS) ? "Too long to measure." : "Calibrate HF ALL first.");
  } else if (L.cab.flags & DT_CABLE_LOADED) {
    l_tp2(10, L_BAR_H + 26, T->warn, "Far end loaded");
#ifdef DT_LITE_SMITH
    l_text(10, L_BAR_H + 49, 0, 1, T->muted, T->panel, "Disconnect load, or coax");
    l_text(10, L_BAR_H + 62, 0, 1, T->muted, T->panel, "is very long / lossy.");
#else
    l_tp1(10, L_BAR_H + 52, T->muted, "Disconnect antenna or load.");
#endif
  } else {
#ifdef DT_LITE_SMITH
    float vf = l_cur_vf();
#else
    float vf = l_coax[ci].vf;
#endif
    float len = 299792458.0f * vf * L.cab.delay / 2;
    float v = feet ? len * 3.28084f : len;
#ifdef DT_LITE_SMITH
    plot_printf(b, sizeof b, v >= 99.95f ? "%.0f" : v < 10.0f ? "%.2f" : "%.1f", ARG_F(v));
#else
    plot_printf(b, sizeof b, v < 10.0f ? "%.2f" : "%.1f", ARG_F(v));
#endif
    int w = l_text(8, L_BAR_H + 22, 0, 5, T->strong, T->panel, b);
    l_tp2(12 + w, L_BAR_H + 52, T->text, feet ? "ft" : "m");
    l_text(L_W - 8, L_BAR_H + 22, 2, 1, sh ? T->warn : T->good, T->panel, sh ? "SHORT" : "OPEN END");
    float alt = feet ? len : len * 3.28084f;
    plot_printf(b, sizeof b, alt < 10.0f ? "%.2f %s" : "%.1f %s", ARG_F(alt), feet ? "m" : "ft");
    l_text(L_W - 8, L_BAR_H + 56, 2, 1, T->muted, T->panel, b);
  }
  int y = L_BAR_H + 86;   // 106
#ifdef DT_LITE_SMITH
  if (l_vf_on()) plot_printf(b, sizeof b, "Custom  VF 0.%02d", l_vf_hh());
  else           plot_printf(b, sizeof b, "%s  VF %.2f", l_coax[ci].name, ARG_F(l_coax[ci].vf));
  l_row(y, "COAX / VF (TAP)", b, T->accent_text); y += 16;
  bool ok = L.cab_done && (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & (DT_CABLE_LOADED | DT_CABLE_ALIAS));
  l_row(y, "FAR END", !ok ? "-" : sh ? "short: a fault?" : "open", sh ? T->warn : T->text); y += 16;
  if (ok) plot_printf(b, sizeof b, "%.1f" NDASH "%.1f dB", ARG_F(L.cab.loss_lo), ARG_F(L.cab.loss_hi));
  else strcpy(b, "-");
  l_row(y, "LOSS (TAP=TABLE)", b, ok ? T->accent_text : T->muted); y += 22;
#else
  plot_printf(b, sizeof b, "%s  VF %.2f", l_coax[ci].name, ARG_F(l_coax[ci].vf));
  l_row(y, "COAX (jog)", b, T->accent_text); y += 16;
  bool ok = L.cab_done && (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & (DT_CABLE_LOADED | DT_CABLE_ALIAS));
  l_row(y, "FAR END", !ok ? "-" : sh ? "short: a fault?" : "open", sh ? T->warn : T->text); y += 26;
#endif
  l_info_icon(10, y, T->muted);
#ifdef DT_LITE_SMITH
  l_lines(32, y - 1, T->muted, 14,
          !L.cab_done ? "Coax on PORT 1, far end OPEN.\nPress MEASURE."
          : sh        ? "Far end reads SHORT (fault?)."
                      : "Press COAX or jog for type.");
#else
  l_lines(32, y - 1, T->muted, 14,
          !L.cab_done ? "Connect coax to PORT 1,\nleave far end open,\nthen press MEASURE."
          : sh        ? "Far end reads as a short.\nIf it should be open,\nthere's a short here."
                      : "Length uses the coax's VF.\nPress COAX or turn jog\nto change cable type.");
#endif
  l_keys_m("COAX", feet ? "M" : "FT", "MEASURE");
}

L_NOINLINE static void l_coax_screen(void) {
  char b[40];
  bool feet = !(L_CFG_FLAGS & L_FLAG_METRES);
  const char *u = feet ? "ft" : "m";
  l_title0("COAX TEST");
  if (!l_live || L.cx_step) {
    l_clr();
    l_hero(86);
  } else {
    l_fp(8, L_BAR_H + 22, L_W - 16, 58);  // jog step: only the length area inside hero card
  }
  if (L.cx_step == 0) {
    if (!l_live) l_tp1(10, L_BAR_H + 5, T->muted, "REAL LENGTH (OPTIONAL)");
    if (L.cx_len10) {
      plot_printf(b, sizeof b, "%d.%d", L.cx_len10 / 10, L.cx_len10 % 10);
      int w = l_text(8, L_BAR_H + 22, 0, 5, T->strong, T->panel, b);
      l_tp2(12 + w, L_BAR_H + 52, T->text, u);
    } else l_tp2(10, L_BAR_H + 34, T->muted, "Not given");
    int st = l_cx_steps[L.cx_lstep];
    if (st < 10) plot_printf(b, sizeof b, "0.1 %s", u);
    else plot_printf(b, sizeof b, "%d %s", st / 10, u);
    l_row(L_BAR_H + 86, "STEP (TAP TO CHANGE)", b, T->accent_text);
    if (!l_live) {
      l_info_icon(10, 134, T->muted);
#ifdef DT_LITE_SMITH
      l_lines(32, 133, T->text, 14, "Length finds VF (0 = skip).\nZ0 needs no length.");
#else
      l_lines(32, 133, T->text, 14, "Enter real length to find\nvelocity factor (VF) too.\nLeave at 0 to skip: Z0\nneeds no length.");
#endif
    }
    l_keys_m("-", "+", "NEXT");
    return;
  }
  if (L.cx_step == 1 || L.cx_step == 2) {
    l_tp1(10, L_BAR_H + 5, T->muted, L.cx_step == 1 ? "STEP 1 OF 2" : "STEP 2 OF 2");
    l_tp1(10, L_BAR_H + 22, T->text, L.cx_step == 1 ? "Far end of the cable:" : "Now put on the far end:");
    l_tp2(10, L_BAR_H + 42, T->accent_text, L.cx_step == 1 ? "OPEN" : "A SHORT");
#ifdef DT_LITE_SMITH
    l_lines(10, 120, T->text, 14, L.cx_step == 1 ? "PORT 1 coax, far end OPEN.\nPress MEASURE." : "Short far end (pin-shield).\nPress MEASURE.");
#else
    l_lines(10, 120, T->text, 14, L.cx_step == 1
            ? "Connect cable to PORT 1 (CH0),\nleave far end open (nothing on it),\nthen press MEASURE."
            : "Put a short on the far end:\nshorting plug or pin to shield,\nthen press MEASURE.");
#endif
    if (L.cx_err) {
#ifdef DT_LITE_SMITH
      static const char *const em[5] = {
        "Calibrate HF/VU first.", "Remove load/antenna.", "Too long to measure.",
        "Reads SHORT. Open end.", "Not SHORT. Check end."
      };
      l_frame(8, 178, L_W - 16, 36, 2, T->warn);
      l_warn_icon(24, 188, 16, T->warn, T->bg);
      l_t1(40, 190, T->warn, em[(L.cx_err - 1) % 5]);
#else
      const char *m1 = L.cx_err == L_CX_NOCAL ? "No reading: calibrate HF ALL" : L.cx_err == L_CX_LOADED ? "Far end loaded: take the" :
                       L.cx_err == L_CX_LONG ? "Too long to measure." : L.cx_err == L_CX_SHORTED ? "Far end reads as a short." : "Far end doesn't read as";
      const char *m2 = L.cx_err == L_CX_NOCAL ? "(and VHF/UHF for short cables)." : L.cx_err == L_CX_LOADED ? "antenna or load off." :
                       L.cx_err == L_CX_LONG ? "" : L.cx_err == L_CX_SHORTED ? "Open it and MEASURE." : "a short. Check and MEASURE.";
      l_frame(8, 178, L_W - 16, 44, 2, T->warn);
      l_warn_icon(24, 188, 16, T->warn, T->bg);
      l_t1(40, 185, T->warn, m1);
      l_t1(40, 200, T->text, m2);
#endif
    }
    l_keys("BACK", NULL, NULL, "MEASURE");
    return;
  }
  // Results
  l_tp1(10, L_BAR_H + 5, T->muted, "IMPEDANCE (Z0)");
  if (L.cx_z0 > 0) {
    plot_printf(b, sizeof b, L.cx_z0 < 100 ? "%.1f" : "%.0f", ARG_F(L.cx_z0));
    int w = l_text(8, L_BAR_H + 22, 0, 5, T->strong, T->panel, b);
    l_tp2(12 + w, L_BAR_H + 52, T->text, OHM);
  } else {
    l_tp2(10, L_BAR_H + 26, T->warn, "Couldn't tell");
    l_tp1(10, L_BAR_H + 52, T->muted, "Try a longer cable or check ends.");
  }
  int y = L_BAR_H + 86;   // 106
  float len = l_cx_len_m();
  if (len > 0 && L.cx.delay > 0) {
    float vf = 2.0f * len / (299792458.0f * L.cx.delay);
    plot_printf(b, sizeof b, "%.2f", ARG_F(vf));
    l_row(y, "VELOCITY FACTOR", b, vf < 0.3f || vf > 1.0f ? T->warn : T->accent_text); y += 16;
    plot_printf(b, sizeof b, "%d.%d %s", L.cx_len10 / 10, L.cx_len10 % 10, u);
    l_rowt(y, "LENGTH (YOURS)", b); y += 16;
    if (vf < 0.3f || vf > 1.0f) { l_t1(8, y + 4, T->warn, "VF unlikely: check length."); y += 16; }
  } else { l_row(y, "VELOCITY FACTOR", "enter a length", T->muted); y += 16; }
  plot_printf(b, sizeof b, "%.1f ns", ARG_F(L.cx.delay * 0.5e9f));
  l_rowt(y, "DELAY (ONE WAY)", b); y += 22;
  l_lines(8, y, T->muted, 14, "Z0 from open and short: needs no VF.\nMost coax is 50 or 75 " OHM ".");
  l_keys_m(feet ? "M" : "FT", NULL, "AGAIN");
}

L_NOINLINE static void l_cal_step_screen(void) {
  char b[48];
  // H4-style top PORT 1 arrow + PORT 2 connector diagram (y = 0..63)
  l_port_arrow();
  // Header strip (y = 64..82)
  l_hline(64, T->border);
  l_bg(0, 65, L_W, 17);
  plot_printf(b, sizeof b, "CALIBRATE " MDOT " %s", l_cal_ranges[L.cal_range].name);
  l_t1(8, 68, T->accent_text, b);
  { char st[] = "STEP 1 OF 3"; st[5] = (char)('1' + L.cal_step); l_tr1(L_W - 8, 68, T->muted, st); }
  l_hline(82, T->border);
  // Clear body under header
  l_bg(0, 83, L_W, L_KEYS_Y - 83);
  plot_printf(b, sizeof b, "Attach the %s", l_cal_part[L.cal_step]);
  l_t2(10, 88, T->strong, b);
#ifdef DT_LITE_SMITH
  if (L.cal_step == 0)
    l_lines(10, 112, T->text, 13, "Screw OPEN onto PORT 1.\nFinger-tight is enough.");
  else {
    plot_printf(b, sizeof b, "Attach %s on PORT 1,\nthen press MEASURE.", l_cal_part[L.cal_step]);
    l_lines(10, 112, T->text, 13, b);
  }
#else
  if (L.cal_step == 0)
    l_lines(10, 112, T->text, 13, "Screw OPEN onto PORT 1 (arrow).\nFinger-tight is enough.");
  else {
    plot_printf(b, sizeof b, "Swap in %s on PORT 1,\nthen press MEASURE.", l_cal_part[L.cal_step]);
    l_lines(10, 112, T->text, 13, b);
  }
#endif
  // 3 step rows (y = 142..213) with H4 ▶ now / ✓ done icons
  int fh2 = l_font_h(2), fh1 = l_font_h(1);
  for (int i = 0; i < 3; i++) {
    int y = 142 + i * 24;
    bool cur = i == L.cal_step, done = i < L.cal_step;
    pixel_t bg = cur ? T->panel : T->bg;
    l_fill(0, y, L_W, 24, bg);
    if (cur) l_fill(0, y, 4, 23, L.cal_warn ? T->warn : T->accent);
    else     l_hline(y + 23, T->rule);
    char n[2] = {(char)('1' + i), 0};
    l_text(10, y + (24 - fh1) / 2, 0, 1, T->muted, bg, n);
    l_text(24, y + (24 - fh2) / 2, 0, 2, cur ? T->accent_text : done ? T->muted : T->text, bg, l_cal_part[i]);
    if (cur && L.cal_warn) {
      l_text(L_W - 10, y + (24 - fh1) / 2, 2, 1, T->warn, bg, "check part");
    } else if (cur) {
      l_tri_right(L_W - 40, y + 12, 4, T->accent_text);
      l_text(L_W - 10, y + (24 - fh1) / 2, 2, 1, T->accent_text, bg, "now");
    } else if (done) {
      l_check(L_W - 50, y + 7, 10, 2, T->good);
      l_text(L_W - 10, y + (24 - fh1) / 2, 2, 1, T->good, bg, "done");
    } else if (i == 2) {
      l_text(L_W - 10, y + (24 - fh1) / 2, 2, 1, T->muted, bg, "50 " OHM);
    }
  }
  // Bottom warning box (with ⚠ icon) or info tip (with [i] icon)
  if (L.cal_warn) {
    static const char *const looks[5] = {"", "an OPEN", "a SHORT", "a LOAD", "a LOAD"};
    l_frame(8, 220, L_W - 16, 54, 2, T->warn);
    l_warn_icon(24, 229, 18, T->warn, T->bg);
    if (L.cal_warn == 5) {
      l_t1(42, 226, T->warn, "OPEN & SHORT match");
      l_lines(42, 241, T->text, 13, "Put OPEN on PORT 1\nand press REDO.");
    } else if (L.cal_warn == 4) {
      l_t1(42, 226, T->warn, L.cal_step == 2 ? "OPEN & LOAD match" : "OPEN read like LOAD");
      l_lines(42, 241, T->text, 13, "Put OPEN on PORT 1\nand press REDO.");
    } else {
      plot_printf(b, sizeof b, "Reads like %s", looks[L.cal_warn]);
      l_t1(42, 226, T->warn, b);
      plot_printf(b, sizeof b, "Step %d needs %s.\nCheck part on PORT 1.", L.cal_step + 1, l_cal_part[L.cal_step]);
      l_lines(42, 241, T->text, 13, b);
    }
    l_keys("BACK", L.cal_warn == 5 ? NULL : "IGNORE", NULL, L.cal_warn >= 4 ? "REDO" : "MEASURE");
  } else {
    l_info_icon(10, 226, T->muted);
#ifdef DT_LITE_SMITH
    l_lines(32, 225, T->muted, 13, "Parts stamped O, S, L.\nWrong parts caught live.");
#else
    l_lines(32, 225, T->muted, 13, "Parts are usually stamped O, S, L.\nWrong parts are caught next step.");
#endif
    l_keys("BACK", NULL, NULL, "MEASURE");
  }
}

L_NOINLINE static void l_cal_done_screen(void) {
  l_title0("CALIBRATE");
  l_clr();
  if (L.cal_bad) {
    l_frame(12, 30, 38, 38, 3, T->warn);
    l_fill(29, 38, 4, 14, T->warn);
    l_fill(29, 56, 4, 4, T->warn);
    l_t2(60, 30, T->warn, "Not saved");
    l_t1(60, 54, T->muted, "Flash didn't keep it");
#ifdef DT_LITE_SMITH
    l_t1(12, 82, T->text, "Save failed. Press REDO.");
#else
    l_lines(12, 82, T->text, 14, "Try once more; if it fails again,\nplease open an issue on GitHub.");
#endif
  } else {
    l_frame(12, 30, 38, 38, 3, T->good);
    l_check(20, 39, 22, 4, T->good);
    l_t2(60, 30, T->strong, "Calibrated");
    l_t1(60, 54, T->muted, "PORT 1 " MDOT " open, short, load");
    int y = 82;
    l_hline(y - 1, T->border);
    l_rowt(y, "RANGE", l_cal_value(L.cal_range)); y += 16;
    l_rowt(y, "POINTS", "101"); y += 16;
    // Highlighted SAVED AS row (H4 style)
    l_fp(0, y, L_W, 20);
    l_fa(0, y, 4, 19);
    l_tp1(10, y + 5, T->muted, "SAVED AS");
    l_text(L_W - 10, y + 5, 2, 1, T->accent_text, T->panel, l_cal_ranges[L.cal_range].name);
    l_hline(y + 19, T->rule);
    y += 30;
#ifdef DT_LITE_SMITH
    l_t1(12, y, T->muted, "Active for bands in range.");
#else
    l_lines(12, y, T->muted, 14, "Every band in this range now\nuses this calibration.");
#endif
  }
  l_keys_m("REDO", NULL, "CHECK");
}

#if !defined(DT_DEBUG) || defined(DT_LITE_SMITH)
// Scannable QR code (always black on white with quiet zone, framed on light themes)
L_NOINLINE static void l_qr_block(int x, int y, const dt_qr_t *q, int scale, const char *label) {
  int side = (q->n + 4) * scale;
  l_fill(x, y, side, side, L_QR_WHITE);
  l_fr1(x - 1, y - 1, side + 2, side + 2);
  int bx = x + 2 * scale, by = y + 2 * scale;
  for (int r = 0; r < q->n; r++) {
    const uint8_t *row = q->bits + r * q->stride;
    for (int c = 0; c < q->n; c++)
      if (row[c >> 3] & (0x80 >> (c & 7)))
        l_fill(bx + c * scale, by + r * scale, scale, scale, L_QR_BLACK);
  }
  l_tc1(x + side / 2, y + side + 4, T->muted, label);
}
#endif

L_NOINLINE static void l_about_screen(void) {
  l_title0("ABOUT");
  l_clr();
#ifdef DT_LITE_SMITH
  // Clean Flipper / Braun About screen: floating folded-ribbon N logo + crisp rule + twin framed QR codes
  l_ns_logo(12, 28, 42);
  l_t2(62, 27, T->strong, "NanoVNA-NS");
  l_t1(62, 49, T->accent_text, "NorthernStudios");
  l_t1(62, 62, T->muted, DT_LITE_VERSION);
  l_fill(0, 78, L_W, 2, T->border);
  l_lines(12, 85, T->muted, 13, "GPLv3 " MDOT " Based on DipStick (DT)\nNanoVNA-D (DiSlord) & edy555.");
  l_tc1(L_W / 2, 122, T->strong, "Scan GitHub Profile & Repo:");
  const int scale = 3, side = (dt_qr_ns_profile.n + 4) * scale, gap = (L_W - 2 * side) / 3;
  l_qr_block(gap, 138, &dt_qr_ns_profile, scale, "@uzzambutt");
  l_qr_block(L_W - gap - side, 138, &dt_qr_ns_repo, scale, "NanoVNA-NS Repo");
  if (L.about_taps >= 5) {
    int sx = 10, sy = 76, sw = L_W - 20, sh = 44;
    l_card(sx, sy, sw, sh, 8);
    l_frame(sx + 4, sy + 4, sw - 8, sh - 8, 1, T->bg);
    l_text(L_W / 2, sy + (sh - l_font_h(2)) / 2, 1, 2, T->bg, T->strong, "NANOVNA-NS");
  }
#else
  // H4 DT square badge + title
  l_fa(12, 28, 42, 42);
  l_text(33, 40, 1, 2, T->on_accent, T->accent, "DT");
  l_t2(64, 28, T->strong, "DipStick");
  l_t1(64, 50, T->text, "by Dude Tested");
  l_t1(64, 63, T->muted, DT_LITE_VERSION);
  l_hline(78, T->border);
  l_lines(12, 84, T->muted, 13, "Free and open source (GPL).\nBuilt on NanoVNA-D by DiSlord,\nfrom NanoVNA by edy555.");
#ifndef DT_DEBUG
  l_tc1(L_W / 2, 132, T->strong, "Enjoying DipStick? Scan:");
  const int scale = 3, side = (dt_qr_coffee.n + 4) * scale, gap = (L_W - 2 * side) / 3;
  l_qr_block(gap, 148, &dt_qr_coffee, scale, "Buy me a coffee");
  l_qr_block(L_W - gap - side, 148, &dt_qr_youtube, scale, "YouTube");
#endif
  if (L.about_taps >= 5) {
    int sx = 8, sy = 80, sw = L_W - 16, sh = 48;
    l_bg(sx, sy, sw, sh);
    l_frame(sx, sy, sw, sh, 3, T->accent);
    l_frame(sx + 6, sy + 6, sw - 12, sh - 12, 1, T->accent);
    l_text(L_W / 2, sy + (sh - l_font_h(2)) / 2, 1, 2, T->accent_text, T->bg, "DUDE APPROVED");
  }
#endif
  l_keys("BACK", NULL, NULL, NULL);                 // back to Settings
}

L_NOINLINE static void l_keypad_screen(void) {
#ifdef DT_LITE_SMITH
  const char *kt = L.kp_target == LKP_TARGET ? "ENTER TARGET" :
                   L.kp_target == LKP_CUST_START ? "START FREQ" :
                   L.kp_target == LKP_CUST_STOP ? "STOP FREQ" :
                   L.kp_target == LKP_VF ? "CUSTOM VF" :
                   L.kp_target == LKP_SIGGEN ? "CW FREQ" :
                   L.kp_target == LKP_DESIGN ? "ANTENNA FREQ" :
                   L.kp_target == LKP_DELAY ? "PORT DELAY" : "ENTER FREQUENCY";
  l_title0(kt);
#else
  l_title0(L.kp_target ? "ENTER TARGET" : "ENTER FREQUENCY");
#endif
  if (!l_live) {
    l_clr();
    l_hero(L_KP_Y - L_BAR_H - 4);
    for (int i = 0; i < 12; i++) {
      int x = (i % 3) * (L_W / 3), y = L_KP_Y + (i / 3) * L_KP_ROW_H;
      int bw = L_W / 3 - 4, bh = L_KP_ROW_H - 4;
#ifdef DT_LITE_SMITH
      l_card(x + 3, y + 3, bw - 2, bh - 2, l_kp_keys[i] == '<' ? 3 : 0);
#else
      l_fp(x + 2, y + 2, bw, bh);
      l_fr1(x + 2, y + 2, bw, bh);
#endif
      if (l_kp_keys[i] == '<') {
#ifdef DT_LITE_SMITH
        l_bs_icon(x + L_W / 6, y + L_KP_ROW_H / 2, T->on_accent);
#else
        l_bs_icon(x + L_W / 6, y + L_KP_ROW_H / 2, T->accent_text);
#endif
      } else {
        char t[2] = {l_kp_keys[i], 0};
#ifdef DT_LITE_SMITH
        l_text(x + L_W / 6, y + (L_KP_ROW_H - l_font_h(2)) / 2, 1, 2, T->strong, T->bg, t);
#else
        l_text(x + L_W / 6, y + (L_KP_ROW_H - l_font_h(2)) / 2, 1, 2, T->text, T->panel, t);
#endif
      }
    }
  }
  l_tf4(L_XY(L_W - 10, 30), L_TF(2, 2, L_W - 22, 1), L.kp[0] ? T->strong : T->muted, L.kp[0] ? L.kp : "0");
#ifdef DT_LITE_SMITH
  char dhb[32];
  const char *hint = L.kp_target == LKP_VF ? "Type 0.30 to 0.99, then SET." : "Type it, then press kHz or MHz.";
  if (L.kp_target == LKP_DELAY) {
    float mm = (float)dt_edelay_ps * 0.299792f * l_cur_vf();
    plot_printf(dhb, sizeof dhb, "Now %dps (~%.0fmm). ps/ns:", (int)dt_edelay_ps, ARG_F(mm));
    hint = dhb;
  }
  l_tf4(L_XY(10, 68), L_TF(0, 1, L_W - 18, 1), L.kp_err ? T->warn : T->muted, L.kp_err ? L.kp_err : hint);
  if (L.kp_target == LKP_VF) l_keys("BACK", "PRESET", NULL, "SET");
  else if (L.kp_target == LKP_DELAY) l_keys("BACK", "ZERO", "ps", "ns");
  else l_keys("BACK", L.kp_target == LKP_TARGET ? "RESET" : NULL, "kHz", "MHz");
#else
  l_tf4(L_XY(10, 68),       L_TF(0, 1, L_W - 18, 1), L.kp_err ? T->warn : T->muted, L.kp_err ? L.kp_err : "Type it, then press kHz or MHz.");
  l_keys("BACK", L.kp_target ? "RESET" : NULL, "kHz", "MHz");    // RESET: the target back to the MODE's frequency
#endif
}

#ifdef DT_LITE_SMITH
__attribute__((noinline, used)) void l_render(void) {
#else
static void l_render(void) {
#endif
  T = &l_themes[L_THEME_IDX];
  l_live = !L.dirty;                     // only a sweep or a value change: no clear, no flash
  L.dirty = L.live = false;
  switch (L.view) {
#ifdef DT_LITE_SMITH
    case LV_MENU:       l_flist("NANOVNA-NS", l_any_cal() ? "CAL OK" : "NO CAL", l_any_cal() ? T->good : T->warn, LM_MAIN_N, 0, l_menu_label, l_menu_value); l_keys("THEME", L_KEY_UP, L_KEY_DOWN, "OPEN"); break;
    case LV_SETTINGS:   l_list("SETTINGS", NULL, T->text, false, LM_SET_N, l_set_label, l_set_value); l_keys_m("UP", "DOWN", "OPEN"); break;
    case LV_BANDS:      l_bands_screen(); break;
    case LV_TOOLS:      l_flist("RF LAB", (L_CFG_FLAGS & DT_FLAG_Z75) ? "75 " OHM : "50 " OHM, T->text, LT_COUNT, 10, l_tools_label, l_tools_value); l_keys_m(L_KEY_UP, L_KEY_DOWN, "OPEN"); break;
    case LV_SMITH:      l_smith_screen(); break;
    case LV_RX:         l_rx_screen(); break;
    case LV_LOGMAG:     l_logmag_screen(); break;
    case LV_S21:        l_s21_screen(); break;
    case LV_CUSTOM:     l_custom_screen(); break;
    case LV_MATCH:      l_match_screen(); break;
    case LV_CABLE_LOSS: l_cable_loss_screen(); break;
    case LV_REF:        l_ref_screen(); break;
    case LV_SIGGEN:     l_siggen_screen(); break;
    case LV_LCR:        l_lcr_screen(); break;
    case LV_TDR:        l_tdr_screen(); break;
    case LV_XTAL:       l_xtal_screen(); break;
    case LV_ANT_DESIGN: l_ant_design_screen(); break;
    case LV_CHOKE:      l_choke_screen(); break;
#else
    case LV_MENU:      l_list("MAIN MENU", l_any_cal() ? "CAL OK" : "NO CAL", l_any_cal() ? T->text : T->warn, true, LM_MAIN_N, l_menu_label, l_menu_value); l_keys(NULL, "UP", "DOWN", "OPEN"); break;
    case LV_SETTINGS:  l_list("SETTINGS", NULL, T->text, false, LM_SET_N, l_set_label, l_set_value); l_keys_m("UP", "DOWN", "OPEN"); break;
    case LV_BANDS:     l_list("BANDS", NULL, T->text, false, DT_BAND_COUNT, l_band_label, l_band_value); l_keys_m("UP", "DOWN", "OPEN"); break;
#endif
    case LV_CAL_SETUP: l_list("CALIBRATE", NULL, T->text, false, L_CAL_PRESETS, l_cal_label, l_cal_value); l_keys_m("UP", "DOWN", "START"); break;
    case LV_CHECK:     l_check_screen(); break;
    case LV_TUNE:      l_tune_screen(); break;
    case LV_CHART:     l_chart_screen(); break;
    case LV_CABLE:     l_cable_screen(); break;
    case LV_COAX:      l_coax_screen(); break;
    case LV_CAL_STEP:  l_cal_step_screen(); break;
    case LV_CAL_DONE:  l_cal_done_screen(); break;
    case LV_ABOUT:     l_about_screen(); break;
    case LV_HF:        l_hf_screen(); break;
    case LV_KEYPAD:    l_keypad_screen(); break;
  }
}

//------------------------------------------------------------------------------
// Input: jog (up/down/push, long push = back), soft keys and taps
//------------------------------------------------------------------------------
static int l_list_len(void) {
#ifdef DT_LITE_SMITH
  if (L.view == LV_TOOLS) return LT_COUNT;
  if (L.view == LV_BANDS) return l_band_grps[L.band_grp & 3].count;
#else
  if (L.view == LV_BANDS) return DT_BAND_COUNT;
#endif
  return L.view == LV_MENU ? LM_MAIN_N : L.view == LV_SETTINGS ? LM_SET_N : L.view == LV_CAL_SETUP ? L_CAL_PRESETS : 0;
}

L_NOINLINE static void l_save_dirty(void) { config_save(); L.dirty = true; }
L_NOINLINE static void l_open_view(uint8_t v) {
#ifdef DT_LITE_SMITH
  if (dt_band < 0) { l_open_bands_at(5); return; }
#else
  if (dt_band < 0) { l_go(LV_BANDS, 5); return; }
#endif
  l_open_band(dt_band);
  l_go(v, 0);
}
static void l_open_check(void) { l_open_view(LV_CHECK); }

#ifdef DT_LITE_SMITH
static void l_chart_cycle(void) {
  L.view = L.view == LV_CHART ? LV_SMITH : L.view == LV_SMITH ? LV_RX : L.view == LV_RX ? LV_LOGMAG : LV_CHART;
  L.dirty = true;
}
#endif

L_NOINLINE static void l_back(void) {
  switch (L.view) {
    case LV_TUNE: l_tune_leave(); l_go(LV_MENU, LM_TUNE); break;
    case LV_HF: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_MENU, LM_HF); break;
    case LV_CAL_STEP: if (dt_band >= 0) dt_select_band(dt_band); l_go(LV_CAL_SETUP, L.cal_range); break;
    case LV_KEYPAD:
#ifdef DT_LITE_SMITH
      l_go(L.kp_target == LKP_TARGET ? LV_CHECK : L.kp_target == LKP_VF ? LV_CABLE :
           L.kp_target == LKP_SIGGEN ? LV_SIGGEN :
           L.kp_target == LKP_DESIGN ? LV_ANT_DESIGN :
           L.kp_target == LKP_DELAY ? (L.cust_from == LV_RX ? LV_RX : LV_SMITH) :
           (L.kp_target == LKP_CUST_START || L.kp_target == LKP_CUST_STOP) ? LV_CUSTOM : LV_TUNE, 0);
#else
      l_go(L.kp_target ? LV_CHECK : LV_TUNE, 0);
#endif
      break;
    case LV_COAX:
      if (L.cx_step == 1 || L.cx_step == 2) { L.cx_step--; L.cx_err = 0; L.dirty = true; break; }
      l_go(LV_MENU, LM_COAX); break;
    case LV_SETTINGS: l_go(LV_MENU, LM_SET); break;
    case LV_ABOUT: l_go(LV_SETTINGS, LM_ABOUT - LM_THEME); break;
#ifdef DT_LITE_SMITH
    case LV_REF: l_go(LV_SETTINGS, LM_QREF - LM_THEME); break;
    case LV_CABLE_LOSS: l_go(LV_CABLE, 0); break;
    case LV_MATCH:
      l_go(L.match_from == LV_CHECK ? LV_CHECK : L.match_from == LV_TUNE ? LV_TUNE : LV_TOOLS,
           L.match_from == LV_TOOLS ? LT_MATCH : 0);
      break;
    case LV_SIGGEN: l_siggen_leave(); l_go(LV_MENU, LM_TOOLS); break;
    case LV_TOOLS: case LV_LOGMAG: case LV_S21: case LV_CUSTOM: case LV_LCR: case LV_TDR:
    case LV_XTAL: case LV_ANT_DESIGN: case LV_CHOKE:
      l_go(LV_MENU, LM_TOOLS); break;
#endif
    case LV_CABLE: l_save_coax(); l_go(LV_MENU, LM_CABLE); break;
    case LV_BANDS: case LV_CHECK: case LV_CHART: case LV_SMITH: case LV_RX: case LV_CAL_SETUP: case LV_CAL_DONE:
      l_go(LV_MENU, L.view == LV_CHECK ? LM_CHECK : L.view == LV_CHART ? LM_CHART : L.view == LV_SMITH ? LM_SMITH :
                    L.view == LV_RX ? LM_RX : L.view == LV_BANDS ? LM_CHECK : LM_CAL);
      break;
    default: break;
  }
}

// The stock screens Lite still shows (ui.c: touch calibration and test,
// firmware update) are landscape: turn the screen for them and back
void dtl_ui_landscape(bool on) {
  if (on) { lcd_set_rotation(0); return; }
  l_rotate();
  L.dirty = true;
}
// The message box (ui.c) is drawn over the portrait screen: redraw it afterwards
void dtl_ui_redraw(void) { L.dirty = true; }
L_NOINLINE static void l_select(void) {
  switch (L.view) {
    case LV_MENU: case LV_SETTINGS:
      switch (L.view == LV_SETTINGS ? LM_THEME + L.sel : L.sel) {
        case LM_CHECK: l_open_view(LV_CHECK); break;
        case LM_TUNE:  l_tune_open(); break;
        case LM_CHART: l_open_view(LV_CHART); break;
#ifdef DT_LITE_SMITH
        case LM_SMITH: l_open_view(LV_SMITH); break;
        case LM_RX:    l_open_view(LV_RX); break;
        case LM_TOOLS: l_go(LV_TOOLS, 0); break;
        case LM_REFZ:  L_CFG_FLAGS ^= DT_FLAG_Z75; l_save_dirty(); break;
        case LM_AVG: {
          uint16_t m = (uint16_t)((L_AVG_MODE + 1) % 3);
          config._vna_mode = (uint16_t)((config._vna_mode & ~(3u << L_AVG_SHIFT)) | (m << L_AVG_SHIFT));
          l_save_dirty();
          break;
        }
        case LM_QREF:  l_go(LV_REF, 0); break;
#else
        case LM_COAX:  L.cx_step = 0; L.cx_err = 0; if (!L.cx_lstep) L.cx_lstep = 1; l_go(LV_COAX, 0); break;
#endif
        case LM_HF:    l_hf_open(); break;
        case LM_CABLE: L.saved_coax = L_CFG_COAX; L.cab_done = 0; l_go(LV_CABLE, 0); break;
        case LM_CAL:   l_go(LV_CAL_SETUP, 0); break;
        case LM_SET:   l_go(LV_SETTINGS, 0); break;
        case LM_THEME: l_set_theme((L_THEME_IDX + 1) % L_THEME_COUNT); l_save_dirty(); break;
        case LM_GEN:   config._band_mode = (config._band_mode + 1) % 3; si5351_set_band_mode(config._band_mode); l_save_dirty(); break;
        case LM_ROT:   L_CFG_FLAGS ^= L_FLAG_ROT_ALT; l_rotate(); l_save_dirty(); break;
        case LM_JOG:   L_CFG_FLAGS ^= L_FLAG_JOG_REV; l_save_dirty(); break;
        case LM_PWR:   L_CFG_BAND ^= L_BAND_PWR_MENU; l_save_dirty(); break;
        case LM_ITU: {
          int r = dt_itu >= DT_ITU_R3 ? DT_ITU_R1 : dt_itu + 1;
          l_itu_store(r);
          dt_itu_apply(r);
          if (dt_band >= 0) dt_select_band(dt_band);
          l_save_dirty();
          break;
        }
#ifndef DT_LITE_SMITH
        case LM_LINK:  apply_VNA_mode(VNA_MODE_CONNECTION, VNA_MODE_TOGGLE); l_save_dirty(); break;   // also moves the shell over
#endif
        case LM_TOUCH:
          // Started by a tap, the finger is still on the row: let it lift first, or the
          // stock routine takes that same tap as its first point and shows only the
          // second (issue #19). It runs in landscape and turns back (dtl_ui_landscape).
          l_touch_wait_up();
          ui_touch_cal_exec();
          l_save_dirty();                             // (it was lost at power-off unless another setting was changed)
          break;
        case LM_DFU:                                 // first press asks, second goes dark for a flash
          if (!L.dfu_armed) { L.dfu_armed = 1; L.dirty = true; break; }
#ifdef __DFU_SOFTWARE_MODE__
          ui_enter_dfu();
#endif
          break;
        case LM_ABOUT: l_go(LV_ABOUT, 0); break;
      }
      break;
#ifdef DT_LITE_SMITH
    case LV_TOOLS:
      switch (L.sel) {
        case LT_ANT_DESIGN: l_des_init(); l_go(LV_ANT_DESIGN, 0); break;
        case LT_LOGMAG: l_open_view(LV_LOGMAG); break;
        case LT_S21:
        case LT_CHOKE:
          if (dt_band >= 0) l_open_band(dt_band);
          else if (!frequency1 || frequency1 <= frequency0) l_open_band(5);
          l_go(L.sel == LT_CHOKE ? LV_CHOKE : LV_S21, 0);
          break;
        case LT_CUSTOM: L.cust_from = LV_TOOLS; l_custom_init(); l_go(LV_CUSTOM, 0); break;
        case LT_MATCH: {
          freq_t f = dt_target_freq ? dt_target_freq : (frequency0 ? get_sweep_frequency(ST_CENTER) : 14200000);
          float s = 99, r = 0, x = 0;
          if (L.have) dt_at_freq(f, &s, &r, &x);
          l_match_open(LV_TOOLS, f, r, x);
          break;
        }
        case LT_SIGGEN: l_siggen_open(); break;
        case LT_LCR:
          if (dt_band >= 0) l_open_band(dt_band);
          else if (!frequency1 || frequency1 <= frequency0) l_open_band(5);
          l_go(LV_LCR, 0);
          break;
        case LT_TDR:
          L.tdr_ok = 0; L.tdr_err = 0;
          if (!L.tdr_zoom) L.tdr_zoom = 2;       // default 4x zoom (0..275 ft on HF cal)
          l_go(LV_TDR, 0);
          break;
        case LT_XTAL:
          if (!frequency1 || frequency1 <= frequency0) l_open_band(5);
          l_go(LV_XTAL, 0);
          break;
        case LT_COAX: L.cx_step = 0; L.cx_err = 0; if (!L.cx_lstep) L.cx_lstep = 1; l_go(LV_COAX, 0); break;
      }
      break;
    case LV_BANDS:
      l_open_band(l_band_grps[L.band_grp & 3].first + L.sel);
      l_go(LV_CHECK, 0);
      break;
    case LV_CHART: case LV_SMITH: case LV_RX: case LV_LOGMAG: l_chart_cycle(); break;
    case LV_S21: case LV_CHOKE: l_s21_capture_thru(); break;
    case LV_ANT_DESIGN: l_des_launch_test(); break;
    case LV_CUSTOM: l_custom_launch(L.cust_from == LV_XTAL ? LV_XTAL : LV_CHART); break;
    case LV_SIGGEN: L.sg_on ^= 1; l_siggen_apply(); L.dirty = true; break;
    case LV_TDR:    l_tdr_measure(); break;
    case LV_LCR: {
      int si = l_lcr_find_srf(NULL);
      if (si >= 0) { L.marker = (int16_t)si; L.live = true; }
      else l_jump_min();
      break;
    }
    case LV_XTAL:   l_s21_capture_thru(); break;
    case LV_MATCH: case LV_CABLE_LOSS: case LV_REF: l_back(); break;
#else
    case LV_BANDS: l_open_band(L.sel); l_go(LV_CHECK, 0); break;
    case LV_CHART: l_back(); break;
#endif
    case LV_CAL_SETUP: l_cal_begin(L.sel); break;
    case LV_CAL_STEP:
      if (L.cal_warn >= 4) { L.cal_step = 0; L.cal_warn = 0; L.dirty = true; }
      else l_cal_measure();
      break;
    case LV_CAL_DONE: l_open_check(); break;
    case LV_CHECK: dt_mode_cycle(1); L.dirty = true; break;   // jog push: next MODE (long push or MENU: back)
    case LV_ABOUT: l_back(); break;
    case LV_HF: l_hf_zoom(); break;
    case LV_KEYPAD:
#ifdef DT_LITE_SMITH
      l_kp_enter(L.kp_target == LKP_VF ? 100 : L.kp_target == LKP_DELAY ? 1000 : 1000000);
#else
      l_kp_enter(L.kp_target == LKP_VF ? 100 : 1000000);
#endif
      break;
    case LV_TUNE: L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; break;
    case LV_CABLE: l_cable_measure(); break;
    case LV_COAX:                                // jog push: the main key
      if (L.cx_step == 0) { L.cx_step = 1; L.dirty = true; }
      else if (L.cx_step == 1) l_cx_open();
      else if (L.cx_step == 2) l_cx_short();
      else l_back();
      break;
  }
}

L_NOINLINE static void l_move(int dir) {
  int n = l_list_len();
  if (n) { L.sel = (L.sel + n + dir) % n; L.dfu_armed = 0; L.dirty = true; return; }
  switch (L.view) {
    case LV_CHECK:
#ifdef DT_LITE_SMITH
    {
      // Upstream cef7e89: jog adjusts TARGET within the sweep (soft keys ▼/▲ still step bands)
      freq_t span = dt_band >= 0 ? (dt_band_hi(dt_band) - dt_band_lo(dt_band)) : (frequency1 - frequency0);
      freq_t st = span / 50;
      if (st < 1000) st = 1000;
      freq_t cur = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
      freq_t nxt = dir > 0 ? (cur + st <= frequency1 ? cur + st : frequency1)
                           : (cur >= frequency0 + st ? cur - st : frequency0);
      if (nxt != cur) { dt_target_freq = nxt; L.live = true; }
      break;
    }
#else
      l_band_step(dir); break;
#endif
    case LV_CHART: case LV_SMITH: case LV_RX: case LV_LOGMAG: case LV_S21: case LV_HF:
#ifdef DT_LITE_SMITH
    case LV_LCR: case LV_CHOKE:
#endif
      L.marker += dir * (sweep_points > 60 ? 2 : 1); L.live = true; break;
#ifdef DT_LITE_SMITH
    case LV_ANT_DESIGN:
      if (L.des_type == 0) {
        int max_top = (L.des_n + 1) > 6 ? (L.des_n + 1) - 6 : 0;
        int nt = (int)L.des_top + dir;
        if (nt < 0) nt = 0;
        if (nt > max_top) nt = max_top;
        if (nt != L.des_top) { L.des_top = (uint8_t)nt; L.dirty = true; }
      } else {
        L.des_type = (uint8_t)((L.des_type + 5 + dir) % 5); L.des_top = 0; L.dirty = true;
      }
      break;
    case LV_TDR:
      L.marker += dir;
      if (L.marker < 0) L.marker = 0;
      if (L.marker >= L_TDR_N) L.marker = L_TDR_N - 1;
      L.live = true;
      break;
    case LV_SIGGEN: {
      freq_t st = l_tune_steps[L.tune_step], f = L.sg_f;
      if (dir > 0 && f + st <= FREQUENCY_MAX) f += st;
      if (dir < 0 && f >= 10000 + st) f -= st;
      if (f != L.sg_f) { L.sg_f = f; if (L.sg_on) si5351_set_frequency(L.sg_f, L.sg_pwr); L.dirty = true; }
      break;
    }
#endif
    case LV_TUNE: {
      freq_t st = l_tune_steps[L.tune_step], f = L.tune_f;
      if (dir > 0 && f + st <= FREQUENCY_MAX) f += st;
      if (dir < 0 && f >= FREQUENCY_MIN + st) f -= st;
      if (f != L.tune_f) { L.tune_f = f; l_tune_apply(); }
      break;
    }
    case LV_CABLE: l_set_coax((L_CFG_COAX + L_COAX_COUNT + dir) % L_COAX_COUNT); L.dirty = true; break;
    case LV_COAX:
      if (L.cx_step == 0) {
        int v = L.cx_len10 + dir * l_cx_steps[L.cx_lstep];
        if (v < 0) v = 0;
        if (v > 9999) v = 9999;
        L.cx_len10 = v; L.live = true;
      }
      break;
    default: break;
  }
}

// UP/DOWN keys on a list: a whole page at a time, onto the page's first row,
// so a long list is a press or two and a tap. Pages wrap round.
static void l_page(int dir) {
  int n = l_list_len();
  int rows = l_vis_rows(L.view);
  if (n <= rows) { l_move(dir); return; }
#ifdef DT_LITE_SMITH
  int pages = (n + rows - 1) / rows, p = L.sel / rows;
  if (dir > 0) p = (p + 1) % pages;
  else if (L.sel % rows == 0) p = (p + pages - 1) % pages;
  L.sel = (uint8_t)(p * rows);
  L.top = (uint8_t)(L.sel > n - rows ? n - rows : L.sel);
  L.dfu_armed = 0; L.dirty = true;
#else
  int pages = (n + rows - 1) / rows, p = L.top / rows;
  if (dir > 0) p = (p + 1) % pages;
  else if (L.top % rows == 0) p = (p + pages - 1) % pages;
  L.top = p * rows; L.sel = L.top; L.dfu_armed = 0; L.dirty = true;
#endif
}

L_NOINLINE static void l_key(int k) {
#ifdef DT_LITE_SMITH
  if (L.view == LV_MENU && k == 0) { l_set_theme((L_THEME_IDX + 1) % L_THEME_COUNT); l_save_dirty(); return; }
  if (k == 0) { l_back(); return; }                // key 0 is MENU / BACK on every other view
  if (L.view == LV_MENU || L.view == LV_TOOLS) {
    if (k == 1) l_move(-1);
    else if (k == 2) l_move(1);
    else l_select();
    return;
  }
  if (L.view == LV_BANDS) {
    if (k == 1) { L.band_grp = (L.band_grp + 1) & 3; L.sel = 0; L.top = 0; L.dirty = true; }
    else if (k == 2) l_page(1);
    else l_select();
    return;
  }
  if (l_list_len()) {
    if (k == 1) l_page(-1);
    else if (k == 2) l_page(1);
    else l_select();
    return;
  }
#else
  int n = l_list_len();
  if (n) {                                         // lists: MENU (not on the main menu), UP, DOWN, the action
    if (k == 0) l_back();
    if (k == 1) l_page(-1);
    if (k == 2) l_page(1);
    if (k == 3) l_select();
    return;
  }
#endif
  switch (L.view) {
    case LV_CHECK:                                  // MENU, ▼, ▲, BANDS (CAL when not calibrated)
#ifdef DT_LITE_SMITH
      if (k < 3) l_band_step(k == 1 ? -1 : 1);
      else if (!l_cal_ok()) l_go(LV_CAL_SETUP, 0);
      else l_open_bands_at(dt_band >= 0 ? dt_band : 5);
#else
      if (k == 0) l_back();
      if (k == 1) l_band_step(-1);
      if (k == 2) l_band_step(1);
      if (k == 3) { if (!l_cal_ok()) l_go(LV_CAL_SETUP, 0); else l_go(LV_BANDS, dt_band >= 0 ? dt_band : 0); }
#endif
      break;
    case LV_CHART: case LV_SMITH: case LV_RX: case LV_LOGMAG: // MENU, ▼, ▲, CHART (or BANDS in non-Smith build)
#ifdef DT_LITE_SMITH
      if (k < 3) l_band_step(k == 1 ? -1 : 1);
      else l_chart_cycle();
#else
      if (k == 0) l_back();
      if (k == 1) l_band_step(-1);
      if (k == 2) l_band_step(1);
      if (k == 3) l_go(LV_BANDS, dt_band >= 0 ? dt_band : 0);
#endif
      break;
#ifdef DT_LITE_SMITH
    case LV_S21: case LV_CHOKE:                     // MENU, ▼, ▲, THRU
      if (k < 3) l_band_step(k == 1 ? -1 : 1);
      else l_s21_capture_thru();
      break;
    case LV_ANT_DESIGN:                             // MENU, TYPE, EL+/MAT, TEST
      if (k == 1) { L.des_type = (uint8_t)((L.des_type + 1) % 5); L.des_top = 0; L.dirty = true; }
      else if (k == 2) {
        if (L.des_type == 0) { L.des_n = L.des_n >= 10 ? 2 : (uint8_t)(L.des_n + 1); L.des_top = 0; }
        else L.des_mat = (uint8_t)((L.des_mat + 1) & 3);
        L.dirty = true;
      } else l_des_launch_test();
      break;
    case LV_CUSTOM:                                 // MENU, S21, CHECK, SWEEP/XTAL
      l_custom_launch(k == 1 ? LV_S21 : k == 2 ? LV_CHECK : L.cust_from == LV_XTAL ? LV_XTAL : LV_CHART);
      break;
    case LV_MATCH:                                  // BACK, 50/75, STUB/L-NET, REFRESH
      if (k == 1) { L_CFG_FLAGS ^= DT_FLAG_Z75; l_save_dirty(); }
      else if (k == 2) { L.match_stub ^= 1; L.dirty = true; }
      else {
        if (L.match_from == LV_TUNE) {
          dt_tune_read(&L.tune_swr, &L.tune_r, &L.tune_x);
          L.match_f = L.tune_f; L.match_r = L.tune_r; L.match_x = L.tune_x;
        } else if (L.have) {
          float s = 99; dt_at_freq(L.match_f, &s, &L.match_r, &L.match_x);
        }
        L.dirty = true;
      }
      break;
    case LV_SIGGEN:                                 // MENU, STEP, PWR, TX ON/OFF
      if (k == 1) { L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.dirty = true; }
      else if (k == 2) { L.sg_pwr = (uint8_t)((L.sg_pwr + 1) & 3); if (L.sg_on) si5351_set_frequency(L.sg_f, L.sg_pwr); L.dirty = true; }
      else { L.sg_on ^= 1; l_siggen_apply(); L.dirty = true; }
      break;
    case LV_LCR:                                    // MENU, ▼, ▲, SRF
      if (k < 3) l_band_step(k == 1 ? -1 : 1);
      else { int si = l_lcr_find_srf(NULL); if (si >= 0) { L.marker = (int16_t)si; L.live = true; } }
      break;
    case LV_TDR:                                    // MENU, COAX, M/FT, MEASURE
      if (k == 1) { l_set_coax((L_CFG_COAX + 1) % L_COAX_COUNT); l_save_dirty(); if (L.tdr_ok) l_tdr_measure(); }
      else if (k == 2) { L_CFG_FLAGS ^= L_FLAG_METRES; l_save_dirty(); }
      else l_tdr_measure();
      break;
    case LV_XTAL:                                   // MENU, SPAN, THRU, ZOOM
      if (k == 1) { L.cust_from = LV_XTAL; l_custom_init(); l_go(LV_CUSTOM, 0); }
      else if (k == 2) l_s21_capture_thru();
      else if (L.have && sweep_points >= 3 && frequency1 > frequency0) {
        int pki = 0; float pk = -999.0f, bw = 0.0f, qv = 0.0f;
        l_s21_bw_q(&pki, &pk, &bw, &qv);
        freq_t fs = getFrequency(pki);
        if (frequency1 - frequency0 > 120000U && fs > 60000U) {
          L.cust_f0 = fs - 25000U; L.cust_f1 = fs + 55000U; l_custom_launch(LV_XTAL);
        } else L.dirty = true;
      }
      break;
#endif
    case LV_TUNE:                                   // MENU, STEP, -, +
#ifndef DT_LITE_SMITH
      if (k == 0) l_back();
#endif
      if (k == 1) { L.tune_step = (L.tune_step + 1) % L_TUNE_STEPS; L.live = true; }
      if (k == 2) l_move(-1);
      if (k == 3) l_move(1);
      break;
    case LV_CABLE:                                  // MENU, COAX, M or FT, MEASURE
#ifndef DT_LITE_SMITH
      if (k == 0) l_back();
#endif
      if (k == 1) l_move(1);
      if (k == 2) { L_CFG_FLAGS ^= L_FLAG_METRES; L.saved_coax = L_CFG_COAX; l_save_dirty(); }
      if (k == 3) l_cable_measure();
      break;
    case LV_COAX:
      if (L.cx_step == 0) {
#ifndef DT_LITE_SMITH
        if (k == 0) { l_back(); break; }
#endif
        if (k == 1) l_move(-1);
        if (k == 2) l_move(1);
        if (k == 3) l_select();
      } else if (L.cx_step < 3) {
#ifndef DT_LITE_SMITH
        if (k == 0) l_back();
#endif
        if (k == 3) l_select();
      } else {                                     // MENU, M or FT, -, AGAIN
#ifndef DT_LITE_SMITH
        if (k == 0) l_go(LV_MENU, LM_COAX);
#endif
        if (k == 3) { L.cx_step = 0; L.dirty = true; }
        if (k == 1) {                            // units: keep the length the same
          float m = l_cx_len_m();
          L_CFG_FLAGS ^= L_FLAG_METRES; config_save();
          float v = (L_CFG_FLAGS & L_FLAG_METRES) ? m : m * 3.28084f;
          L.cx_len10 = (int16_t)(v * 10.0f + 0.5f);
          L.dirty = true;
        }
      }
      break;
    case LV_CAL_STEP:
#ifndef DT_LITE_SMITH
      if (k == 0) l_back();
#endif
      if (k == 1 && L.cal_warn && L.cal_warn != 5) l_cal_advance();
      if (k == 3) l_select();
      break;
    case LV_CAL_DONE:                               // MENU, REDO, -, CHECK
#ifndef DT_LITE_SMITH
      if (k == 0) l_back();
#endif
      if (k == 1) l_cal_begin(L.cal_range);
      if (k == 3) l_open_check();
      break;
    case LV_ABOUT:
#ifndef DT_LITE_SMITH
      if (k == 0) l_back();
#endif
      break;
    case LV_KEYPAD:                                 // BACK, RESET/PRESET/ZERO, kHz/ps, MHz/SET/ns
#ifdef DT_LITE_SMITH
      if (L.kp_target == LKP_VF) {
        if (k == 1) { l_vf_clear(); config_save(); l_back(); }
        else if (k == 3) l_kp_enter(100);
        break;
      }
      if (L.kp_target == LKP_DELAY) {
        if (k == 1) { dt_edelay_ps = 0; l_back(); }
        else l_kp_enter(k == 2 ? 1 : 1000);
        break;
      }
#else
      if (k == 0) l_back();
#endif
      if (k == 1 && L.kp_target == LKP_TARGET) { dt_mode_apply(); l_go(LV_CHECK, 0); }
      if (k == 2) l_kp_enter(1000);
      if (k == 3) l_kp_enter(1000000);
      break;
    case LV_HF:                                     // MENU, V/U or HF, -, CHECK (CAL if no cal)
#ifdef DT_LITE_SMITH
      if (k == 1) { L.scan_vu ^= 1; l_hf_open(); }
#else
      if (k == 0) l_back();
#endif
      if (k == 3) l_hf_zoom();
      break;
    default: break;
  }
}

#ifdef DT_LITE_SMITH
L_NOINLINE static void l_scrub(int x, int gx, int gw, int n) {
  if (x >= gx && x < gx + gw && n > 1) {
    L.marker = (int16_t)((x - gx) * (n - 1) / (gw - 1));
    L.live = true;
  }
}
#endif
static void l_touch(int x, int y) {
  if (y >= L_KEYS_Y) { l_key(x * 4 / L_W); return; }
#ifdef DT_LITE_SMITH
  if (L.view == LV_MENU || L.view == LV_TOOLS) {
    int y0 = L_BAR_H + 5;
    if (y >= y0) {
      int r = (y - y0) / L_FROW_H, i = L.top + r;
      if (r < L_FROWS && i < l_list_len()) { L.sel = (uint8_t)i; l_select(); }
    }
    return;
  }
  if (L.view == LV_BANDS) {
    if (y >= L_BAR_H && y < L_BAND_Y) { L.band_grp = (uint8_t)(x * 4 / L_W); L.sel = 0; L.top = 0; L.dirty = true; return; }
    if (y >= L_BAND_Y) {
      int r = (y - L_BAND_Y) / L_ROW_H, i = L.top + r;
      if (r < L_BAND_ROWS && i < l_list_len()) { L.sel = i; l_select(); }
    }
    return;
  }
#endif
  int n = l_list_len();
  if (n && y >= L_BAR_H) {
#ifdef DT_LITE_SMITH
    int y0 = L_BAR_H + 4;
    if (y < y0) return;
    int r = (y - y0) / L_ROW_H, i = L.top + r;
#else
    int r = (y - L_BAR_H) / L_ROW_H, i = L.top + r;
#endif
    if (r < L_ROWS && i < n) { if (L.sel != i) L.dfu_armed = 0; L.sel = i; l_select(); }
    return;
  }
  if (L.view == LV_ABOUT) { if (L.about_taps < 5 && ++L.about_taps == 5) L.dirty = true; return; }
  if (L.view == LV_KEYPAD) {
    if (y >= L_KP_Y) {
      int row = (y - L_KP_Y) / L_KP_ROW_H, col = x * 3 / L_W;
      if (row >= 0 && row < 4 && col >= 0 && col < 3) l_kp_press(l_kp_keys[row * 3 + col]);
    }
    return;
  }
  if (L.view == LV_COAX && L.cx_step == 0 && y >= 104 && y < 128) { L.cx_lstep = (L.cx_lstep + 1) % 3; L.live = true; return; }
#ifdef DT_LITE_SMITH
  switch (L.view) {
    case LV_TUNE:
      if (y >= 92 && y < 127)  l_kp_open(LKP_TUNE);
      else if (y >= 131 && y < 149) l_match_open(LV_TUNE, L.tune_f, L.tune_r, L.tune_x);
      return;
    case LV_CHECK:
      if (y >= 104 && y < 119 && L.have) {
        freq_t target = dt_target_freq ? dt_target_freq : get_sweep_frequency(ST_CENTER);
        float s = 99, r = 0, xi = 0; dt_at_freq(target, &s, &r, &xi);
        l_match_open(LV_CHECK, target, r, xi);
      } else if (y >= 134 && y < 149) l_kp_open(LKP_TARGET);
      else if (y >= 149 && y < 164) { dt_mode_cycle(1); L.dirty = true; }
      else if (y >= 195 && y < 265) l_ghost_toggle();
      return;
    case LV_CABLE:
      if (y >= L_BAR_H && y < 106 && L.cab_done) {
        l_save_coax(); L.tdr_ok = 0; L.tdr_err = 0; if (!L.tdr_zoom) L.tdr_zoom = 2; l_go(LV_TDR, 0); l_tdr_measure();
      } else if (y >= 106 && y < 122) l_kp_open(LKP_VF);
      else if (y >= 138 && y < 154 && L.cab_done && (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & (DT_CABLE_LOADED | DT_CABLE_ALIAS)))
        l_go(LV_CABLE_LOSS, 0);
      return;
    case LV_SIGGEN:
      if (y >= 88 && y < 134) l_kp_open(LKP_SIGGEN);
      else if (y >= 140 && y < 172) l_key(y < 156 ? 1 : 2);
      return;
    case LV_LCR:
      if (y >= 182 && y < 260) l_scrub(x, 10, L_W - 20, sweep_points);
      return;
    case LV_ANT_DESIGN:
      if (y >= L_BAR_H && y < 64) l_kp_open(LKP_DESIGN);
      else if (y >= 64 && y < 86) {
        if (x < 82) L.des_mat = (uint8_t)((L.des_mat + 1) & 3);
        else if (x < 158) {
          if (L.des_type == 0) { L.des_n = L.des_n >= 10 ? 2 : (uint8_t)(L.des_n + 1); L.des_top = 0; }
          else { L.des_type = (uint8_t)((L.des_type + 1) % 5); L.des_top = 0; }
        } else L.des_cm ^= 1;
        L.dirty = true;
      } else if (L.des_type == 0 && L.des_n >= 6 && y >= 154 && y < 264) l_move(y >= 209 ? 1 : -1);
      return;
    case LV_CHOKE:
      if (y >= L_BAR_H && y < 70) l_jump_min();
      else if (y >= 128 && y < 258) l_scrub(x, 26, L_W - 34, sweep_points);
      return;
    case LV_TDR:
      if (y >= L_BAR_H && y < 68 && L.tdr_ok) l_tdr_next_peak();
      else if (y >= 72 && y < 258) l_scrub(x, 24, L_W - 32, L_TDR_N);
      else if (y >= 258) {
        if (x >= 70 && x < 120 && L.tdr_ok) l_tdr_next_peak();
        else if (x >= 120 && x < 172) { L.tdr_zoom = (uint8_t)((L.tdr_zoom + 1) & 3); if (L.tdr_ok) l_tdr_measure(); else L.dirty = true; }
      }
      return;
    case LV_CUSTOM:
      if (y >= 82 && y < 126) l_kp_open(LKP_CUST_START);
      else if (y >= 130 && y < 174) l_kp_open(LKP_CUST_STOP);
      else if (y >= 216 && y < 248) {
        L.cust_f0 = x < 82 ? 1000000 : x < 157 ? 88000000 : 50000000;
        L.cust_f1 = x < 82 ? 30000000 : x < 157 ? 108000000 : 470000000;
        L.dirty = true;
      }
      return;
    case LV_CHART: case LV_LOGMAG: case LV_S21: case LV_RX: case LV_SMITH: case LV_HF:
      if (L.view == LV_HF && !L.hf_ok) return;
      if (y >= L_BAR_H && y < 68) { l_jump_min(); return; }
      if (L.view == LV_HF) { if (y >= 72 && y < 176) l_scrub(x, L_CHART_X, L_CHART_W, sweep_points); return; }
      if (L.view == LV_SMITH) {
        if (y >= 261) {
          if (x >= 146 && x < 196) { L.cust_from = LV_SMITH; l_kp_open(LKP_DELAY); }
          else if (x >= 196) l_delta_toggle();
        } else if (L.have && sweep_points > 1 && y >= 72) {
          int best = -1; int32_t bd = 900;
          for (int i = 0; i < sweep_points; i++) {
            int px, py; l_sm_xy(i, &px, &py);
            int32_t d = (px - x) * (px - x) + (py - y) * (py - y);
            if (d < bd) { bd = d; best = i; }
          }
          if (best >= 0) { L.marker = best; L.live = true; }
        }
        return;
      }
      if (y >= 72 && y < 261) {
        if (L.view == LV_CHART && x < L_CHART_X + 4) { L.swr_zoom ^= 1; L.dirty = true; }
        else { int gx = L.view == LV_CHART ? L_CHART_X : L.view == LV_RX ? 10 : 26; l_scrub(x, gx, L_W - gx - 8 - (L.view == LV_RX ? 2 : 0), sweep_points); }
      } else if (y >= 261) {
        if (L.view == LV_CHART)       { if (x >= 66 && x < 103) l_jump_min(); else if (x >= 103 && x < 148) l_ghost_toggle(); else if (x >= 148 && x < 188) l_delta_toggle(); }
        else if (L.view == LV_LOGMAG) { if (x >= 84 && x < 130) l_jump_min(); else if (x >= 130 && x < 172) l_delta_toggle(); }
        else if (L.view == LV_S21)    { if (x >= 70 && x < 113) { if (L.s21_phase) l_jump_min(); else l_ghost_toggle(); } else if (x >= 113 && x < 150) { L.s21_phase ^= 1; L.dirty = true; } else if (x >= 150 && x < 188) l_delta_toggle(); }
        else                          { if (x >= 76 && x < 122) { L.cust_from = LV_RX; l_kp_open(LKP_DELAY); } else if (x >= 122 && x < 162) l_delta_toggle(); }
      }
      return;
    default: return;
  }
#else
  if (L.view == LV_TUNE && y >= 92 && y < 140) { l_kp_open(0); return; }
  if (L.view == LV_CHECK) {
    if (y >= 124 && y < 140) { l_kp_open(1); return; }
    if (y >= 140 && y < 156) { dt_mode_cycle(1); L.dirty = true; return; }
  }
  if ((L.view == LV_CHART || (L.view == LV_HF && L.hf_ok && y < 176)) && y >= 72 && y < 261) {
    if (x >= L_CHART_X && x < L_CHART_X + L_CHART_W) {
      L.marker = (x - L_CHART_X) * (sweep_points - 1) / (L_CHART_W - 1);
      L.live = true;
    }
  }
#endif
}

// Jog held left or right: keep moving until it is let go, as on the H4 (dt_jog_hold).
#define L_HOLD_DELAY MS2ST(400)
static void l_jog_hold(int d) {
#ifdef DT_LITE_SMITH
  if (L.view == LV_CABLE) return;
#else
  if (L.view == LV_CHECK || L.view == LV_CABLE) return;
#endif
  systime_t t0 = chVTGetSystemTimeX(), last = t0;
  int n = 0;
  if (L.dirty || L.live) l_render();
  while (get_buttons() & (BUTTON_UP | BUTTON_DOWN)) {
    chThdSleepMilliseconds(10);
    systime_t now = chVTGetSystemTimeX();
    if (now - t0 < L_HOLD_DELAY) continue;
    if (now - last < (n < 8 ? MS2ST(120) : MS2ST(60))) continue;
    last = now;
    int steps = l_list_len() || n < 24 ? 1 : n < 48 ? 3 : 8;   // lists: one row at a time
    for (int i = 0; i < steps; i++) l_move(d);
    n++;
    if (L.dirty || L.live) l_render();
  }
  last_button = get_buttons();                     // the release is not a new press
  last_button_down_ticks = chVTGetSystemTimeX();
}

static void dt_ui_input(void) {
  if (operation_requested & OP_LEVER) {
    uint16_t status = btn_check();
    if (status & EVT_BUTTON_SINGLE_CLICK) {
      if (btn_wait_release() == EVT_BUTTON_DOWN_LONG) l_back();
      else l_select();
    }
    // As on the H4: with the ports on top, the wheel's UP is down the screen;
    // the other orientation swaps it back, and Jog: reversed swaps both
    int d = (status & EVT_UP) ? 1 : (status & EVT_DOWN) ? -1 : 0;
    if (L_CFG_FLAGS & L_FLAG_ROT_ALT) d = -d;
    if (L_CFG_FLAGS & L_FLAG_JOG_REV) d = -d;
    if (d) { l_move(d); l_jog_hold(d); }
  }
  if (operation_requested & OP_TOUCH) {
    if (touch_check() == EVT_TOUCH_PRESSED) {
      int lx, ly;
      touch_position(&lx, &ly);                  // landscape panel coordinates
      if (L_CFG_FLAGS & L_FLAG_ROT_ALT) l_touch(ly, LCD_WIDTH - 1 - lx);
      else                              l_touch(LCD_HEIGHT - 1 - ly, lx);
      l_touch_wait_up_or_cmd();   // (not "until RELEASED": a routine run by the tap may have seen the release already)
    }
  }
  if ((L.dirty || L.live) && L.active) l_render();
}

//------------------------------------------------------------------------------
// Sweep results, start
//------------------------------------------------------------------------------
bool dt_ui_draw(uint16_t redraw) {
  if (!L.active) return false;
  if ((redraw & REDRAW_PLOT) && !dt_sweep_fresh) {
    // What is swept changed (update_frequencies() asks for REDRAW_PLOT too) and no sweep of
    // it has completed: measured[] still holds the old one, so wait for the fresh sweep
    L.have = false;
    L.dirty = true;
  } else if (redraw & REDRAW_PLOT) {
    dt_sweep_fresh = false;
    if (L.view == LV_TUNE) {
      dt_tune_read(&L.tune_swr, &L.tune_r, &L.tune_x);
      if (L.tune_swr < 50.0f && (!L.tune_best || L.tune_swr < L.tune_best)) L.tune_best = L.tune_swr;
      L.live = true;
#ifdef DT_LITE_SMITH
    } else if (L.view == LV_MATCH) {
      if (L.match_from == LV_TUNE) dt_tune_read(&L.tune_swr, &L.tune_r, &L.tune_x);
      else L.have = true;
#endif
    } else if (L.view == LV_CHECK || L.view == LV_CHART || L.view == LV_SMITH || L.view == LV_RX ||
               L.view == LV_LOGMAG || L.view == LV_S21 || L.view == LV_LCR || L.view == LV_XTAL ||
               L.view == LV_CHOKE || (L.view == LV_HF && L.hf_ok)) {
      dt_analyze(&L.res);
      L.have = true;
#ifdef DT_LITE_SMITH
      l_ghost_update_env();
#endif
      L.live = true;
    }
  }
  if (L.dirty || L.live) l_render();
  return true;
}

void dt_ui_enter(void) {
  L.active = true;
#ifdef DT_LITE_SMITH
  L.mk_ref = -1;
#endif
  l_rotate();
  l_go(LV_MENU, LM_CHECK);
}

void dt_ui_start(void) {
  dt_itu_apply(l_itu_load());
  dt_ui_enter();
  int b = (int)(L_CFG_BAND & 0x1F) - 1;
  if (b >= 0 && b < DT_BAND_COUNT && dt_band_cal_slot(b) >= 0) {
    l_open_band(b);                              // the band is kept either way: Antenna Check opens on it
    if (!(L_CFG_BAND & L_BAND_PWR_MENU)) l_go(LV_CHECK, 0);
  }
}
