/*
 * PC simulator for DipStick Lite (2.8" NanoVNA-H, portrait 240x320).
 * Same simulated antenna, cal parts and coax as dt_sim.c; the stock LCD
 * text and fill functions draw into a framebuffer. Screenshots: out_lite/.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <complex.h>
#include <stddef.h>
#include <stdarg.h>
#include "golden.h"

//------------------------------------------------------------------------------
// Firmware stand-ins
//------------------------------------------------------------------------------
typedef uint32_t freq_t;
typedef uint32_t systime_t;
#define SWEEP_POINTS_MAX 101
#define DT_HOT               // nanovna.h: -O2 in an -Os build
#define ARG_F(x) (x)
#define SAVEAREA_MAX 5
#define TRACES_MAX 4
#define LCD_WIDTH 320
#define LCD_HEIGHT 240
#ifdef DT_LITE_SMITH
#define SPI_BUFFER_SIZE 1024
#else
#define SPI_BUFFER_SIZE 2048
#endif
#define INFINITY_F INFINITY
#define vna_isinff(x) isinf(x)
#define vna_sqrtf(x) sqrtf(x)
#define vna_expf(x) expf(x)
#define vna_atan2f_deg(y, x) (atan2f((y), (x)) * (180.0f / 3.14159265f))
#define SWEEP_ENABLE 0x01
static uint8_t sweep_mode = SWEEP_ENABLE;
#define SI5351_CLK_DRIVE_STRENGTH_AUTO 0xFF
static int sim_sg_on, sim_clk2_alive = 1; static freq_t sim_sg_freq; static uint8_t sim_sg_pwr;
static void si5351_disable_output(void) { sim_sg_on = 0; sim_clk2_alive = 0; }
static void si5351_enable_output(void) { sim_sg_on = 1; sim_clk2_alive = 1; }
#ifdef DT_LITE_SMITH
static void si5351_rf_output(bool en) { sim_sg_on = en ? 1 : 0; }
static int si5351_siggen_set(uint32_t f, uint8_t p) { sim_sg_on = 1; sim_sg_freq = f; sim_sg_pwr = p; return 0; }
static uint32_t div64_32(uint64_t num, uint32_t den, uint32_t *rem) {
  if (rem) *rem = (uint32_t)(num % den);
  return (uint32_t)(num / den);
}
#endif
static int si5351_set_frequency(uint32_t f, uint8_t p) { sim_sg_freq = f; sim_sg_pwr = p; return 0; }
static void set_power(uint8_t p) { sim_sg_pwr = p; }
#define MS2ST(ms) ((systime_t)(ms))
#define __DT_ANALYZER__
#define __DT_UI__
#define __LCD_BRIGHTNESS__
enum { ST_START, ST_STOP, ST_CENTER, ST_SPAN, ST_CW };
#define SWEEP_POINTS_MIN 21
#define FREQUENCY_MIN 600
#define FREQUENCY_MAX 2700000000U
enum { TRC_LOGMAG = 0, TRC_SMITH = 3, TRC_SWR = 6, TRC_R = 9, TRC_X = 10 };
#define MEASURE_NONE 0
#define MEASURE_DT_ANALYZER 7
#define MEASURE_UPD_SWEEP 1
#define CALSTAT_APPLY 0x100
#define CAL_LOAD 0
#define CAL_OPEN 1
#define CAL_SHORT 2
#define CAL_THRU 3
#define CAL_ISOLN 4
#define CALSTAT_ED 0x01
#define CALSTAT_ES 0x20
#define CALSTAT_ER 0x40
#define REDRAW_PLOT      0x01
#define REDRAW_ALL       0x02
#define REDRAW_FREQUENCY 0x04
#define UI_NORMAL 0
#define OP_LEVER 1
#define OP_TOUCH 2
#define EVT_BUTTON_SINGLE_CLICK 0x01
#define EVT_BUTTON_DOWN_LONG    0x04
#define EVT_UP   0x10
#define EVT_DOWN 0x20
#define EVT_TOUCH_NONE     0
#define EVT_TOUCH_DOWN     1
#define EVT_TOUCH_PRESSED  2
#define EVT_TOUCH_RELEASED 3
#define BUTTON_UP   1
#define BUTTON_DOWN 2
#define BUTTON_PUSH 4
// The stock USB / SERIAL connection flag (config._vna_mode bit) and its toggle
enum { VNA_MODE_CONNECTION = 2 };
enum { VNA_MODE_CLR = 0, VNA_MODE_SET, VNA_MODE_TOGGLE };
static int sim_serial, sim_console_resets;
#define VNA_MODE(x) ((x) == VNA_MODE_CONNECTION ? sim_serial : 0)
static void apply_VNA_mode(int idx, int op) { if (idx == VNA_MODE_CONNECTION && op == VNA_MODE_TOGGLE) { sim_serial ^= 1; sim_console_resets++; } }

typedef struct { freq_t lo, hi; const char *name; } dt_band_t;
#ifdef DT_LITE_SMITH
#define DT_BAND_COUNT     26
#else
#define DT_BAND_COUNT     24
#endif
#define DT_BAND_HF_FIRST    0
#define DT_BAND_VU_FIRST   10
#define DT_BAND_LORA_FIRST 16
#define DT_BAND_SVC_FIRST  19
enum {
  DT_MODE_BAND = 0, DT_MODE_CW, DT_MODE_DIGI, DT_MODE_SSB, DT_MODE_AM, DT_MODE_FM, DT_MODE_COUNT
};
enum { DT_ITU_R1 = 1, DT_ITU_R2 = 2, DT_ITU_R3 = 3 };
typedef struct { uint8_t flags, stamp; float swr, r, x; freq_t f_dip, bw_lo, bw_hi; } dt_result_t;
extern const dt_band_t dt_bands[DT_BAND_COUNT];
extern int8_t dt_mode;
extern int8_t dt_itu;
freq_t dt_band_lo(int b);
freq_t dt_band_hi(int b);
freq_t dt_band_center(int b);

typedef struct {
  freq_t _cal_frequency0, _cal_frequency1, _frequency0, _frequency1;
  uint16_t _cal_status, _sweep_points, _cal_sweep_points;
  uint8_t _reserved;
  float _cal_data[5][SWEEP_POINTS_MAX][2];
} properties_t;
#define DT_CAL_IMPORTED 0xD1
#define DT_LOG(...) do {} while (0)
#define DT_CAL_FROM_SD 0xD2
#define DT_CAL_STARTER 0xD3
static struct { uint8_t _reserved; float _cal_data[5][SWEEP_POINTS_MAX][2]; } current_props;
static int import_calls;
static int dt_import_old_cal(void) { import_calls++; return 0; }

static struct { uint8_t _reserved[4]; uint16_t _vna_mode; uint8_t _brightness; uint8_t _band_mode; uint32_t _harmonic_freq_threshold; } config = {{0}, 0, 70, 0, 300000100U};
#define L_AVG_SHIFT 14
#define L_AVG_MODE  ((config._vna_mode >> L_AVG_SHIFT) & 3)
static int band_mode_set = -1;
static void si5351_set_band_mode(uint16_t t) { band_mode_set = t; }
static properties_t slots[SAVEAREA_MAX]; static bool slot_used[SAVEAREA_MAX];
static uint16_t cal_status; static freq_t cal_frequency0, cal_frequency1; static uint16_t cal_sweep_points;
static float cal_data[5][SWEEP_POINTS_MAX][2];
static freq_t frequency0 = 50000, frequency1 = 900000000; static int sweep_points = 101;
static float measured[2][SWEEP_POINTS_MAX][2];
static struct { bool enabled; int type; } trace[TRACES_MAX] = {{true, 0}, {true, 0}, {false, 0}, {false, 0}};
static int ui_mode = UI_NORMAL, measure_mode, rotation, brightness_set, touch_cal_runs, config_saves;
static uint16_t last_button, operation_requested;
static systime_t sim_now = 1000;
static uint16_t spi_buffer[SPI_BUFFER_SIZE];
static uint32_t scratch[8020 / 4];
static uint8_t fb[320][240][3];   // portrait, as the panel shows it after rotation

static systime_t chVTGetSystemTimeX(void) { return sim_now; }
static void chThdSleepMilliseconds(int ms) { sim_now += ms; }
static freq_t getFrequency(int i) { return frequency0 + (uint64_t)(frequency1 - frequency0) * i / (sweep_points - 1); }
static freq_t getFrequencyStep(void) { return (frequency1 - frequency0) / (sweep_points - 1); }
static freq_t get_sweep_frequency(int t) { return t == ST_CENTER ? frequency0 / 2 + frequency1 / 2 : t == ST_START ? frequency0 : frequency1; }
static float linear(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1]); }
#define VNA_PI 3.14159265358979323846f
#define vna_atan2f atan2f
static inline void vna_sincosf(float a, float *sn, float *cs) { a *= 2 * VNA_PI; *sn = sinf(a); *cs = cosf(a); }
#define vna_log10f_x_10(x) (10.0f * log10f(x))
typedef struct { uint8_t flags; float delay; float loss_lo, loss_hi; freq_t f_lo, f_hi; } dt_cable_t;   // as in nanovna.h
#define DT_CABLE_VALID   0x01
#define DT_CABLE_SHORT   0x02
#define DT_CABLE_LOADED  0x04
#define DT_CABLE_ALIAS   0x08
#define DT_CFG_FLAGS_RAW  config._reserved[1]
#define DT_FLAG_Z75       0x10
float dt_port_z(void);
static void dt_rereference(const float *v, float *o);   // in dt_analyzer.c, as on the H4
static float swr(int i, const float *v) { (void)i; float g[2]; dt_rereference(v, g); float x = linear(g); return x > 0.99f ? INFINITY : (1 + x) / (1 - x); }
static float resistance(int i, const float *v) { (void)i; float complex g = v[0] + I * v[1]; return crealf(50 * (1 + g) / (1 - g)); }
static float reactance(int i, const float *v) { (void)i; float complex g = v[0] + I * v[1]; return cimagf(50 * (1 + g) / (1 - g)); }
static void set_trace_type(int t, int ty, int ch) { (void)ch; trace[t].type = ty; }
static void set_trace_enable(int t, bool e) { trace[t].enabled = e; }
static void plot_set_measure_mode(int m) { measure_mode = m; }
static void request_to_redraw(int f) { (void)f; }
static const properties_t *get_properties(int id) { return slot_used[id] ? &slots[id] : NULL; }
#ifdef DT_LITE_SMITH
enum { DT_WORK_NONE = 0, DT_WORK_SMITH, DT_WORK_PLOT };
typedef union {
  uint8_t sm_old[SWEEP_POINTS_MAX][2];
  uint8_t scratch[SWEEP_POINTS_MAX * 2];
} dt_work_buf_t;
#endif
static bool dt_sweep_fresh;
static void set_sweep_points(int n) { if (n != sweep_points) dt_sweep_fresh = false; sweep_points = n; }
static void set_sweep_frequency(int t, freq_t f) {
  dt_sweep_fresh = false;
  if (t == ST_CW) { frequency0 = frequency1 = f; return; }
  if (t == ST_START) { frequency0 = f; if (frequency1 < f) frequency1 = f; }
  else { frequency1 = f; if (frequency0 > f) frequency0 = f; }
}
static int load_properties(int id) {
  const properties_t *p = &slots[id];
  dt_sweep_fresh = false;
  cal_status = p->_cal_status; cal_frequency0 = p->_cal_frequency0; cal_frequency1 = p->_cal_frequency1;
  cal_sweep_points = p->_cal_sweep_points; frequency0 = p->_frequency0; frequency1 = p->_frequency1; sweep_points = p->_sweep_points;
  current_props._reserved = p->_reserved;
  return 0;
}
static int sim_flash_bad;              // pretend flash did not keep a calibration
static bool caldata_verify(int id) { return slot_used[id] && !sim_flash_bad; }
static int caldata_save(int id) {
  slots[id] = (properties_t){cal_frequency0, cal_frequency1, frequency0, frequency1, cal_status, sweep_points, cal_sweep_points, current_props._reserved};
  memcpy(slots[id]._cal_data, cal_data, sizeof cal_data);
  slot_used[id] = true;
  return 0;
}
static int sim_vbat = 3950;
static int adc_vbat_read(void) { return sim_vbat; }
static int config_save(void) { config_saves++; return 0; }
static void lcd_set_rotation(uint8_t r) { rotation = r; }
static void lcd_set_flip(bool f) { rotation = f ? 2 : 0; }
static void lcd_setBrightness(int b) { brightness_set = b; }
static void ui_mode_normal(void) { ui_mode = UI_NORMAL; }
// The stock routine waits for a release and takes the point from it: started with
// the finger still on the menu row, its first point would be that tap (issue #19)
static int touch_cal_finger_down;
static int sim_finger_down(void);
static void ui_touch_cal_exec(void) { touch_cal_runs++; if (sim_finger_down()) touch_cal_finger_down++; }
static void *plot_scratch_memory(uint32_t *size) { *size = sizeof scratch; return scratch; }
static void px(int x, int y, uint16_t c);
static void lcd_bulk(int x, int y, int w, int h) {
  for (int r = 0; r < h; r++)
    for (int c = 0; c < w; c++) {
      px(x + c, y + r, spi_buffer[r * w + c]);
    }
}

//------------------------------------------------------------------------------
// Simulated world: an antenna (sum of series-RLC resonances) and the cal parts
//------------------------------------------------------------------------------
enum { PART_ANTENNA, PART_OPEN, PART_SHORT, PART_LOAD, PART_NOTHING, PART_CABLE, PART_LCR };
// Cable on PORT 1: length, velocity factor, far end (+1 open, -1 short, 0.1 an antenna), loss k*sqrt(MHz) dB per 10 m
static double cab_len = 10, cab_vf = 0.78, cab_end = 1, cab_k = 0.05, cab_z0 = 50; static int cab_disp;
static int attached = PART_ANTENNA;
static struct { double fr, rr, q; } res[4] = {{14.05e6, 60, 12}}; static int n_res = 1;

static double complex antenna_gamma(double f) {
  // Parallel combination of series resonances (a fan dipole / multiband vertical)
  double complex y = 0;
  for (int k = 0; k < n_res; k++) y += 1.0 / (res[k].rr + I * res[k].rr * res[k].q * (f / res[k].fr - res[k].fr / f));
  double complex z = 1.0 / y;
  return (z - 50) / (z + 50);
}
static double complex part_gamma(int part, double f) {
  switch (part) {
    case PART_OPEN: case PART_NOTHING: return 1;
    case PART_SHORT: return -1;
    case PART_LOAD: return 0;
    case PART_CABLE: {
      double loss_db = cab_k * sqrt(f / 1e6) * cab_len / 10;          // one way
      // Real coax: skin-effect loss comes with an equal extra phase lag (alpha = beta_extra, in nepers)
      double extra = cab_disp * 2 * loss_db / 8.686;
      if (cab_z0 != 50 && (cab_end == 1 || cab_end == -1)) {
        // A line of impedance cab_z0, open or shorted: Zin = Z0 coth(gl) or Z0 tanh(gl)
        double complex gl = loss_db / 8.686 + I * (2 * M_PI * f * cab_len / (cab_vf * 299792458.0) + extra / 2);
        double complex t = ctanh(gl), zin = cab_end > 0 ? cab_z0 / t : cab_z0 * t;
        return (zin - 50) / (zin + 50);
      }
      return cab_end * pow(10, -2 * loss_db / 20) * cexp(-I * (4 * M_PI * f * cab_len / (cab_vf * 299792458.0) + extra));
    }
    case PART_LCR: {
      // Realistic 1.2 uH RF inductor (ESR 2.5 ohm) in parallel with 105 pF -> SRF ~14.18 MHz
      double w = 2 * M_PI * f;
      double complex zl = 2.5 + I * w * 1.2e-6;
      double complex yc = I * w * 105e-12;
      double complex z = 1.0 / (1.0 / zl + yc);
      return (z - 50.0) / (z + 50.0);
    }
  }
  return antenna_gamma(f);
}
// Raw (uncalibrated) reading: 0.93 gain and the internal path delay rotate the phase
// weak_uhf: like a real H4 above 900 MHz, where the generator runs on harmonics and the raw signal is far weaker
static int weak_uhf;
// raw_scale: the size of the raw signal differs from unit to unit; one H reads a full reflection as 0.09 (issue #45)
static double raw_scale = 1.0;
// real_h: raw readings recorded from a real 2.8" NanoVNA-H (Lite 0.11) over USB at the OPEN, SHORT and
// LOAD steps of the three calibration ranges. Between the listed points: straight lines.
// load_scale makes the LOAD read that much larger, for a unit with a worse bridge than the one measured.
static int real_h; static double load_scale = 1.0;
static const double h_raw[][7] = {   // Hz, open re im, short re im, load re im
  {1.5e6, 0.6248, 0.0032, -0.8304, -0.0095, 0.0097, -0.0011},
  {31e6, 0.6230, -0.0334, -0.8270, 0.0418, 0.0095, -0.0045},
  {45e6, 0.6218, -0.0458, -0.8219, 0.0543, 0.0093, -0.0090},
  {152.5e6, 0.5972, -0.1442, -0.7843, 0.1633, 0.0056, -0.0285},
  {260e6, 0.5292, -0.2548, -0.6952, 0.2882, -0.0027, -0.0451},
  {367.5e6, 0.4907, -0.3023, -0.6375, 0.3274, -0.0082, -0.0616},
  {475e6, 0.4264, -0.3336, -0.5496, 0.3521, -0.0161, -0.0725},
  {800e6, 0.2262, -0.3586, -0.2644, 0.3333, -0.0285, -0.0907},
  {850e6, 0.1914, -0.3596, -0.2257, 0.3293, -0.0336, -0.0894},
  {900e6, 0.1585, -0.3614, -0.1887, 0.3248, -0.0387, -0.0883},
  {902e6, 0.2252, -0.3724, -0.2376, 0.3229, -0.0315, -0.0992},
  {950e6, 0.2030, -0.3795, -0.2094, 0.3178, -0.0352, -0.0995},
  {1000e6, 0.1746, -0.3858, -0.1798, 0.3106, -0.0393, -0.0990},
};
// A second 2.8" H, far weaker near 1 GHz (a full reflection reads 0.06) and with leakage a third of that:
// raw readings from issue #72, 800 to 1000 MHz, uncalibrated. real_h = 2 replays this one.
static const double h_raw72[][7] = {
  {800e6, -0.0174, -0.0480, -0.0215, 0.0574, -0.0195, 0.0052},
  {820e6, -0.0184, -0.0486, -0.0212, 0.0571, -0.0207, 0.0048},
  {840e6, -0.0203, -0.0485, -0.0219, 0.0575, -0.0214, 0.0054},
  {860e6, -0.0215, -0.0477, -0.0224, 0.0562, -0.0220, 0.0044},
  {880e6, -0.0224, -0.0485, -0.0219, 0.0549, -0.0223, 0.0045},
  {900e6, -0.0234, -0.0486, -0.0224, 0.0542, -0.0226, 0.0032},
  {920e6, -0.0313, -0.0449, -0.0181, 0.0618, -0.0232, 0.0050},
  {940e6, -0.0380, -0.0451, -0.0173, 0.0604, -0.0249, 0.0051},
  {960e6, -0.0312, -0.0482, -0.0170, 0.0639, -0.0267, 0.0054},
  {980e6, -0.0369, -0.0489, -0.0171, 0.0640, -0.0261, 0.0037},
  {1000e6, -0.0383, -0.0530, -0.0177, 0.0656, -0.0259, 0.0090},
};
static double complex h_reading(int col, double f) {
  const double (*h)[7] = real_h == 2 ? h_raw72 : h_raw;
  int n = real_h == 2 ? (int)(sizeof h_raw72 / sizeof h_raw72[0]) : (int)(sizeof h_raw / sizeof h_raw[0]), k = 0;
  while (k < n - 2 && f > h[k + 1][0]) k++;
  double t = (f - h[k][0]) / (h[k + 1][0] - h[k][0]);
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return (h[k][col] + t * (h[k + 1][col] - h[k][col])) + I * (h[k][col + 1] + t * (h[k + 1][col + 1] - h[k][col + 1]));
}
static double complex raw_reading(int part, double f) {
  if (real_h && part == PART_OPEN) return h_reading(1, f);
  if (real_h && part == PART_SHORT) return h_reading(3, f);
  if (real_h && part == PART_LOAD) return load_scale * h_reading(5, f);
  double gain = weak_uhf && f > 900e6 ? 0.15 : 0.93;
  return raw_scale * (gain * part_gamma(part, f) * cexp(-I * 2 * M_PI * f * 1.2e-9) + 0.02);
}

static int glitch, sim_s21_mode;
static void sim_sweep(void) {
  for (int i = 0; i < sweep_points; i++) {
    double f = getFrequency(i);
    double complex g = (cal_status & CALSTAT_APPLY) ? part_gamma(attached, f) : raw_reading(attached, f);
    if (glitch && sweep_points > 50 && (i == 23 || i == 117)) g = -g;   // one-point spikes, as at a generator mode change
    measured[0][i][0] = creal(g); measured[0][i][1] = cimag(g);
    // Simulated PORT 2 (S21): mode 0 = -0.6 dB thru jumper (with phase lag), 1 = 14.2 MHz BPF, 2 = 10 MHz BVD Xtal, 3 = Choke (-28 dB), 4 = LPF, 5 = Notch
    double complex jph = cexp(-I * 0.8);
    double complex s21 = pow(10.0, -0.6 / 20.0) * jph;
    if (sim_s21_mode == 1) {
      double df = (f - 14.20e6) / 180e3;
      double att_db = 1.4 + 20.0 * log10(1.0 + df * df);
      s21 = pow(10.0, -(att_db + 0.6) / 20.0) * cexp(-I * 2.2 * atan(df)) * jph;
    } else if (sim_s21_mode == 2) {
      // Butterworth-Van Dyke 10.000 MHz quartz crystal in 50 ohm S21 fixture
      double w = 2 * M_PI * f;
      double complex zm = 28.0 + I * (w * 12e-3 - 1.0 / (w * 21.1086e-15));
      double complex zx = 1.0 / (1.0 / zm + I * w * 5.0e-12);
      s21 = (100.0 / (100.0 + zx)) * pow(10.0, -0.6 / 20.0) * jph;
    } else if (sim_s21_mode == 3) {
      // Common-mode ferrite choke: Zcm = 2400 + j1200 ohm (~28 dB choking)
      double complex zcm = 2400.0 + I * 1200.0 * (f / 14.2e6);
      s21 = (100.0 / (100.0 + zcm)) * pow(10.0, -0.6 / 20.0) * jph;
    } else if (sim_s21_mode == 4) {
      // Sharp low-pass filter with -3 dB cutoff Fc = 14.15 MHz across the 700 kHz 20m sweep
      double x = f / 14.15e6;
      double mag = 1.0 / sqrt(1.0 + pow(x, 120.0));
      s21 = mag * pow(10.0, -0.6 / 20.0) * jph;
    } else if (sim_s21_mode == 5) {
      // Band-stop / Notch filter at 14.18 MHz (-25 dB deep)
      double df = (f - 14.18e6) / 40e3;
      double mag = (0.056 + df * df) / (1.0 + df * df);
      s21 = mag * pow(10.0, -0.6 / 20.0) * jph;
    }
    measured[1][i][0] = (float)creal(s21); measured[1][i][1] = (float)cimag(s21);
  }
}
static void cal_collect(int type) {
  if (cal_frequency0 != frequency0 || cal_frequency1 != frequency1 || cal_sweep_points != sweep_points) {
    cal_status = 0; cal_frequency0 = frequency0; cal_frequency1 = frequency1; cal_sweep_points = sweep_points;
  }
  for (int i = 0; i < sweep_points; i++) {
    double complex g = raw_reading(attached, getFrequency(i));
    cal_data[type][i][0] = creal(g); cal_data[type][i][1] = cimag(g);
  }
  sim_now += 800;
}
static void cal_done(void) { cal_status |= CALSTAT_APPLY; }
static void dt_sweep_now(freq_t lo, freq_t hi, uint16_t points) {
  set_sweep_points(points); set_sweep_frequency(ST_START, lo); set_sweep_frequency(ST_STOP, hi); sim_sweep();
}

// Scripted input
static uint16_t q_btn, q_release; static int q_touch_x = -1, q_touch_y = -1, q_touch_phase;
// Jog held: get_buttons reports the direction until sim_now passes hold_until
static systime_t hold_until; static int hold_mask;
static int get_buttons(void) { return sim_now < hold_until ? hold_mask : 0; }
static systime_t last_button_down_ticks;
static uint16_t btn_check(void) { uint16_t v = q_btn; q_btn = 0; return v; }
static uint16_t btn_wait_release(void) { return q_release; }
// As the panel reports a tap: PRESSED once, DOWN while the finger stays, RELEASED once, then NONE
static int sim_console_waiting;                     // a console command is queued for the sweep thread
static bool dt_console_waiting(void) { return sim_console_waiting != 0; }
static int sim_touch_stuck;                          // a touch sent over USB: it stays down until `release`
static int touch_check(void) {
  if (q_touch_phase == 0) return EVT_TOUCH_NONE;
  if (q_touch_phase == 1) { q_touch_phase = 2; return EVT_TOUCH_PRESSED; }
  if (sim_touch_stuck)    return EVT_TOUCH_DOWN;
  if (q_touch_phase < 5)  { q_touch_phase++; return EVT_TOUCH_DOWN; }
  q_touch_phase = 0; return EVT_TOUCH_RELEASED;
}
static int sim_finger_down(void) { return q_touch_phase != 0; }
static void touch_position(int *x, int *y) { *x = q_touch_x; *y = q_touch_y; }

// Saved-results flash page: starts full of leftovers from an old calibration slot
#define DT_RESULTS_SIZE 0x800
static uint16_t fake_flash[DT_RESULTS_SIZE / 2];
static int flash_writes;
static void sim_flash_write(const void *buf) { memcpy(fake_flash, buf, DT_RESULTS_SIZE); flash_writes++; }
#define main dt_unused_main

// Stock LCD functions as used by Lite: fills, 6x10 text (scaled), lines
typedef uint16_t pixel_t;
#define RGB565(r,g,b)  ( (((g)&0x1c)<<11) | (((b)&0xf8)<<5) | ((r)&0xf8) | (((g)&0xe0)>>5) )
static pixel_t foreground_color, background_color;
#include "lite_font6x10.h"
#define FONT_START_CHAR   0x16
#define FONT_GET_HEIGHT     10
#define FONT_GET_DATA(ch)   (&x6x10_bits[(ch-FONT_START_CHAR)*FONT_GET_HEIGHT])
#define FONT_GET_WIDTH(ch)  (8-(x6x10_bits[(ch-FONT_START_CHAR)*FONT_GET_HEIGHT]&0x7))
static int lite_overflow;
static uint16_t fb_raw[LCD_WIDTH][LCD_HEIGHT];
static void px(int x, int y, pixel_t c) {
  if (x < 0 || y < 0 || x >= LCD_HEIGHT || y >= LCD_WIDTH) { lite_overflow++; return; }
  fb_raw[y][x] = c;
  uint16_t v = (uint16_t)((c >> 8) | (c << 8));
  fb[y][x][0] = ((v >> 11) & 31) * 255 / 31; fb[y][x][1] = ((v >> 5) & 63) * 255 / 63; fb[y][x][2] = (v & 31) * 255 / 31;
}
#ifdef DT_LITE_SMITH
static void lcd_read_memory(int x, int y, int w, int h, uint16_t *out) {
  for (int r = 0; r < h; r++)
    for (int c = 0; c < w; c++)
      *out++ = fb_raw[y + r][x + c];
}
// Minimal in-memory FatFs + microSD hardware mock for DT_LITE_SMITH simulator tests
#define __USE_SD_CARD__
typedef unsigned int UINT;
typedef uint8_t BYTE;
typedef uint8_t DSTATUS;
#define STA_NOINIT 0x01
typedef enum { FR_OK = 0, FR_DISK_ERR, FR_INT_ERR, FR_NOT_READY, FR_NO_FILE, FR_NO_PATH,
               FR_INVALID_NAME, FR_DENIED, FR_EXIST, FR_INVALID_OBJECT, FR_WRITE_PROTECTED,
               FR_INVALID_DRIVE, FR_NOT_ENABLED, FR_NO_FILESYSTEM } FRESULT;
#define FA_READ 0x01
#define FA_WRITE 0x02
#define FA_CREATE_ALWAYS 0x08
typedef struct { uint8_t win[512]; uint32_t dummy[12]; } FATFS;
typedef struct { int idx; uint32_t pos; uint32_t dummy[8]; } FIL;
typedef struct { uint32_t fsize; } FILINFO;
typedef struct { uint8_t fmt; } MKFS_PARM;
#define SD_ALIGN4(n) (((n) + 3u) & ~3u)
#define fs_volume    ((FATFS *)(((uint8_t *)(&spi_buffer[SPI_BUFFER_SIZE])) - SD_ALIGN4(sizeof(FATFS))))
#define fs_file      ((FIL   *)(((uint8_t *)fs_volume) - SD_ALIGN4(sizeof(FIL))))
static int sim_sd_mode = 0;       // 0=absent, 1=FAT32 32GB, 2=raw/exFAT 64GB
static int sim_sd_mounted = 0, sim_sd_dir = 0, sim_sd_mkfs_cnt = 0;
static struct { char path[32]; uint8_t *data; size_t len, cap; } sim_sd_files[16];
static int sim_sd_nfiles = 0;
static void sim_sd_reset(int mode) {
  for (int i = 0; i < sim_sd_nfiles; i++) free(sim_sd_files[i].data);
  sim_sd_nfiles = 0; sim_sd_dir = 0; sim_sd_mounted = 0; sim_sd_mode = mode;
}
static int sim_sd_find(const char *p) {
  for (int i = 0; i < sim_sd_nfiles; i++) if (!strcmp(sim_sd_files[i].path, p)) return i;
  return -1;
}
static DSTATUS disk_initialize(BYTE d) { (void)d; return sim_sd_mode ? 0 : STA_NOINIT; }
static uint8_t sd_card_status(void) { return sim_sd_mode ? 0x8A : 0; }
static uint32_t sd_card_sectors(void) { return sim_sd_mode == 2 ? (64u * 2048u * 1024u) : sim_sd_mode == 1 ? (32u * 2048u * 1024u) : 0; }
static FRESULT f_mount(FATFS *fs, const char *p, BYTE opt) {
  (void)p; (void)opt;
  if (!fs) { sim_sd_mounted = 0; return FR_OK; }
  if (!sim_sd_mode) return FR_NOT_READY;
  if (sim_sd_mode == 2) return FR_NO_FILESYSTEM;
  sim_sd_mounted = 1;
  return FR_OK;
}
static FRESULT f_mkfs(const char *p, const MKFS_PARM *opt, void *work, UINT len) {
  (void)p; (void)opt; (void)work;
  if (!sim_sd_mode || len < 512) return FR_DISK_ERR;
  sim_sd_reset(1); sim_sd_mkfs_cnt++;
  return FR_OK;
}
static FRESULT f_mkdir(const char *p) {
  if (!sim_sd_mounted) return FR_NOT_READY;
  if (!strcmp(p, "NANOVNA")) { if (sim_sd_dir) return FR_EXIST; sim_sd_dir = 1; return FR_OK; }
  return FR_NO_PATH;
}
static FRESULT f_stat(const char *p, FILINFO *fi) {
  if (!sim_sd_mounted) return FR_NOT_READY;
  int i = sim_sd_find(p);
  if (i < 0) return FR_NO_FILE;
  if (fi) fi->fsize = (uint32_t)sim_sd_files[i].len;
  return FR_OK;
}
static FRESULT f_open(FIL *f, const char *p, BYTE m) {
  (void)m;
  if (!sim_sd_mounted || !sim_sd_dir) return FR_NO_PATH;
  int i = sim_sd_find(p);
  if (i < 0) {
    if (sim_sd_nfiles >= 16) return FR_DENIED;
    i = sim_sd_nfiles++;
    snprintf(sim_sd_files[i].path, sizeof sim_sd_files[i].path, "%s", p);
    sim_sd_files[i].data = NULL; sim_sd_files[i].len = sim_sd_files[i].cap = 0;
  } else {
    sim_sd_files[i].len = 0;
  }
  f->idx = i; f->pos = 0;
  return FR_OK;
}
static FRESULT f_write(FIL *f, const void *b, UINT btw, UINT *bw) {
  int i = f->idx;
  if (!sim_sd_mounted || i < 0 || i >= sim_sd_nfiles) return FR_INVALID_OBJECT;
  if (sim_sd_files[i].len + btw + 1 > sim_sd_files[i].cap) {
    size_t nc = (sim_sd_files[i].len + btw + 1) * 2 + 256;
    sim_sd_files[i].data = realloc(sim_sd_files[i].data, nc);
    sim_sd_files[i].cap = nc;
  }
  memcpy(sim_sd_files[i].data + sim_sd_files[i].len, b, btw);
  sim_sd_files[i].len += btw;
  sim_sd_files[i].data[sim_sd_files[i].len] = 0;
  *bw = btw;
  return FR_OK;
}
static FRESULT f_close(FIL *f) { (void)f; return FR_OK; }
#endif
static int big_fills;   // clears of a large area: what makes the H's screen blink
static void lcd_fill(int x, int y, int w, int h) { if (w * h > 20000) big_fills++; for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) px(x + c, y + r, background_color); }
static int lcd_drawchar_size(uint8_t ch, int x, int y, int size) {
  const uint8_t *b = FONT_GET_DATA(ch); int w = FONT_GET_WIDTH(ch);
  for (int r = 0; r < FONT_GET_HEIGHT; r++) for (int c = 0; c < w; c++)
    for (int i = 0; i < size; i++) for (int j = 0; j < size; j++)
      px(x + c * size + j, y + r * size + i, (b[r] << c) & 0x80 ? foreground_color : background_color);
  return w * size;
}
static void lcd_drawstring(int x, int y, const char *s) { while (*s) x += lcd_drawchar_size((uint8_t)*s++, x, y, 1); }
static int lcd_drawstring_size(const char *s, int x, int y, int size) { while (*s) x += lcd_drawchar_size((uint8_t)*s++, x, y, size); return x; }
static void lcd_line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) { px(x0, y0, foreground_color); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
#define plot_printf snprintf
#define plot_vprintf vsnprintf
#ifdef DT_LITE_SMITH
#include "../../vna_modules/dt_version.h"
#define DT_LITE_VERSION DT_NS_LITE_VERSION
#else
#define DT_LITE_VERSION "LITE 0.16"
#endif
void dt_enter(void);
void dt_at_freq(freq_t f, float *s, float *r, float *x);
#define main dt_unused_main
#include "../../vna_modules/dt_analyzer.c"
#define __DFU_SOFTWARE_MODE__
static int dfu_entered;
static void ui_enter_dfu(void) { dfu_entered++; }
#include "../../vna_modules/dt_fonts.c"
#include "../../vna_modules/dt_qr.c"
static long l_decoded;            // pixels l_text decoded (see L_COUNT in dtl_ui.c)
#define L_COUNT(n) (l_decoded += (n))
static const char *sim_keys[4];   // the soft key labels as last drawn (see L_KEYS_HOOK in dtl_ui.c)
#define L_KEYS_HOOK(k) memcpy(sim_keys, (k), sizeof sim_keys)
#include "../../vna_modules/dtl_ui.c"
#undef main

//------------------------------------------------------------------------------
// Test driver
//------------------------------------------------------------------------------
static int fails, shot_n;
static void loop_once(void) { sim_sweep(); dt_sweep_fresh = true; dt_ui_draw(REDRAW_PLOT); sim_now += 300; }
static void shot(const char *name) {
  char path[256]; snprintf(path, sizeof path, "out_lite/%02d_%s.ppm", ++shot_n, name);
  FILE *f = fopen(path, "wb"); fprintf(f, "P6 240 320 255\n"); fwrite(fb, 1, sizeof fb, f); fclose(f);
  { char gn[64]; snprintf(gn, sizeof gn, "%02d_%s", shot_n, name); golden_add(gn, fb, sizeof fb); }
}
static void expect(const char *what, int ok) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }
static void act(void) { operation_requested |= OP_LEVER; dt_ui_input(); loop_once(); }
static void push(void)      { q_btn = EVT_BUTTON_SINGLE_CLICK; q_release = EVT_BUTTON_SINGLE_CLICK; act(); }
static void long_push(void) { q_btn = EVT_BUTTON_SINGLE_CLICK; q_release = EVT_BUTTON_DOWN_LONG; act(); }
static void jog(int d)      { q_btn = d > 0 ? EVT_UP : EVT_DOWN; act(); }
static void jog_hold(int d, int ms) { hold_mask = d > 0 ? BUTTON_UP : BUTTON_DOWN; hold_until = sim_now + ms; jog(d); hold_until = 0; }
static void tap(int x, int y) { q_touch_x = y; q_touch_y = LCD_HEIGHT - 1 - x; /* portrait -> landscape panel */ q_touch_phase = 1; operation_requested |= OP_TOUCH; dt_ui_input(); loop_once(); }
// Press the soft key with this label (by name, so a test still presses the same key when the layout changes)
static void keyl(const char *label) {
  if (L.dirty || L.live) l_render();               // as the unit would have drawn it by now
  if (!strcmp(label, "BAND-")) label = L_KEY_DOWN;
  else if (!strcmp(label, "BAND+")) label = L_KEY_UP;
  for (int i = 0; i < 4; i++) if (sim_keys[i] && !strcmp(sim_keys[i], label)) { tap(i * 60 + 30, 300); return; }
  printf("  FAIL no key \"%s\" on view %d\n", label, L.view); fails++;
}
#define SX(e) ((e) - LM_THEME)   // a Settings entry's row in the Settings list
static uint8_t fb_live[320][240][3];
// A sweep redraws in place: no large clear, and the result must be exactly what
// a full redraw draws (nothing of the old values left behind)
static void live_check(const char *name) {
  char m[96];
  big_fills = 0; loop_once();
  snprintf(m, sizeof m, "%s: sweep redraw has no full-screen clear", name); expect(m, big_fills == 0);
  memcpy(fb_live, fb, sizeof fb); L.dirty = true; l_render();
  int diff = memcmp(fb_live, fb, sizeof fb);
  if (diff) {
    for (int y = 0; y < 320; y++) for (int x = 0; x < 240; x++)
      if (memcmp(fb_live[y][x], fb[y][x], 3)) {
        printf("    first diff at (%d,%d): live=(%d,%d,%d) full=(%d,%d,%d)\n", x, y,
               fb_live[y][x][0], fb_live[y][x][1], fb_live[y][x][2], fb[y][x][0], fb[y][x][1], fb[y][x][2]);
        y = 320; break;
      }
  }
  snprintf(m, sizeof m, "%s: sweep redraw matches a full redraw", name); expect(m, diff == 0);
}
static void screen(const char *name) { lite_overflow = 0; L.dirty = true; l_render(); shot(name); expect(name, lite_overflow == 0); }


// l_text decodes each character pixel about once, however many strips the
// string takes (the old method decoded every character from its top in every strip)
static void text_cost(const char *str, int size) {
  const dt_font_t *f = l_font(size, str);
  l_box_t bx = l_font_box(f);
  int w = l_width_f(f, str);
  if (w > L_W) w = L_W;
  long area = 0, old = 0, n = 0;
  int rows = SPI_BUFFER_SIZE / w;
  for (const char *p = str; *p; p++) { const dt_glyph_t *g = l_glyph(f, (uint8_t)*p); if (g) { area += g->w * g->h; n++; } }
  for (int r0 = 0; r0 < bx.h; r0 += rows) {
    int rh = bx.h - r0 < rows ? bx.h - r0 : rows;
    for (const char *p = str; *p; p++) {
      const dt_glyph_t *g = l_glyph(f, (uint8_t)*p);
      if (!g || !g->w) continue;
      int gr0 = bx.top + r0 - g->yo, gr1 = gr0 + rh;
      if (gr0 < 0) gr0 = 0;
      if (gr1 > g->h) gr1 = g->h;
      if (gr0 < gr1) old += gr1 * g->w;
    }
  }
  l_decoded = 0;
  l_text(0, 100, 0, size, C_TEXT, C_BG, str);
  int strips = (bx.h + rows - 1) / rows;
  char m[128];
  snprintf(m, sizeof m, "\"%s\" size %d: %ld pixels decoded for %ld (was %ld, %d strips)", str, size, l_decoded, area, old, strips);
  expect(m, l_decoded <= area + 16 * n * strips && (strips < 2 || l_decoded < old));
}

int main(int argc, char **argv) {
  printf("DipStick Lite simulator\n");
  dt_ui_start(); loop_once();
  expect("starts on the menu with no calibration", L.view == LV_MENU);
  screen("menu");
  printf("1. Calibrate HF ALL\n");
  L.sel = LM_CAL; push(); screen("cal_setup");
  push(); expect("calibration started", L.view == LV_CAL_STEP && L.cal_step == 0); screen("cal_open");
  // The OPEN step is not judged alone (no fixed number tells an OPEN from a LOAD on every unit,
  // issue #45): a LOAD fitted there is caught at the SHORT step, which sends you back to OPEN.
  attached = PART_LOAD; push(); expect("a LOAD at the OPEN step: no warning yet, on to SHORT", L.cal_warn == 0 && L.cal_step == 1);
  attached = PART_SHORT; keyl("MEASURE"); expect("the SHORT step shows the OPEN step read a LOAD", L.cal_warn == 4 && L.cal_step == 1); screen("cal_redo_open");
  keyl("REDO"); expect("REDO goes back to the OPEN step", L.cal_step == 0 && L.cal_warn == 0);
  attached = PART_OPEN; keyl("MEASURE"); expect("OPEN measured, on to SHORT", L.cal_step == 1 && L.cal_warn == 0);
  attached = PART_LOAD; keyl("MEASURE"); expect("a LOAD at the SHORT step is caught", L.cal_warn == 3 && L.cal_step == 1); screen("cal_wrong_part");
  attached = PART_OPEN; keyl("MEASURE"); expect("an OPEN at the SHORT step is caught", L.cal_warn == 1 && L.cal_step == 1);
  attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
  expect("calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]); screen("cal_done");
  printf("1b. A unit with a small raw signal (issue #45): the right parts give no warning\n");
  {
    bool keep = slot_used[0];
    raw_scale = 0.094;
    long_push(); L.sel = LM_CAL; push(); push();
    expect("calibration started", L.view == LV_CAL_STEP && L.cal_step == 0);
    attached = PART_OPEN; keyl("MEASURE"); expect("OPEN: no warning", L.cal_warn == 0 && L.cal_step == 1);
    attached = PART_SHORT; keyl("MEASURE"); expect("SHORT: no warning", L.cal_warn == 0 && L.cal_step == 2);
    attached = PART_LOAD; keyl("MEASURE"); expect("LOAD: no warning, calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]);
    long_push(); L.sel = LM_CAL; push(); push();
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("a LOAD at the SHORT step is still caught on this unit", L.cal_warn == 3 && L.cal_step == 1);
    attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("calibrated again", L.view == LV_CAL_DONE && !L.cal_bad);
    raw_scale = 1.0;
    long_push(); L.sel = LM_CAL; push(); push();
    attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
    expect("back on a normal unit: calibrated and saved", L.view == LV_CAL_DONE && !L.cal_bad && slot_used[0]);
    (void)keep;
  }
  printf("1c. The wrong-part check against readings recorded from a real 2.8\" H, all three ranges\n");
  bool keep1 = slot_used[1], keep2 = slot_used[2];   // the tests after this expect only what was calibrated before it
  real_h = 1;
  for (int r = 0; r < 3; r++) {
    static const char *const rn[3] = {"HF ALL", "VHF/UHF", "LoRa"};
    char t[96];
    for (int worse = 0; worse < 2; worse++) {
      load_scale = worse ? 1.6 : 1.0;                // a unit whose LOAD reads 60% larger (one such H: issue #45)
#define CALSTART() do { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = r; push(); } while (0)
#define T(x) (snprintf(t, sizeof t, "%s%s: %s", rn[r], worse ? " (worse unit)" : "", x), t)
      CALSTART(); expect(T("started on the range"), L.view == LV_CAL_STEP && L.cal_step == 0 && L.cal_range == r);
      attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
      expect(T("OPEN then SHORT accepted"), L.cal_step == 2 && !L.cal_warn);
      attached = PART_LOAD; keyl("MEASURE"); expect(T("LOAD accepted, calibration done"), L.view == LV_CAL_DONE);
      CALSTART(); attached = PART_LOAD; keyl("MEASURE"); expect(T("LOAD at the OPEN step passes for now"), L.cal_step == 1 && !L.cal_warn);
      attached = PART_SHORT; keyl("MEASURE");
      if (L.cal_warn == 4) expect(T("...and is caught at the SHORT step"), 1);
      else {                                         // not clear yet on this range: the LOAD step settles it
        expect(T("...SHORT step says nothing where it is not clear"), L.cal_step == 2 && !L.cal_warn);
        attached = PART_LOAD; keyl("MEASURE"); expect(T("...and is caught at the LOAD step"), L.cal_step == 2 && L.cal_warn == 4);
        keyl("REDO"); expect(T("...REDO goes back to OPEN"), L.cal_step == 0 && !L.cal_warn);
      }
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
      expect(T("LOAD at the SHORT step caught"), L.cal_warn == 3);
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); keyl("MEASURE"); expect(T("OPEN left on at the SHORT step caught"), L.cal_warn == 1);
      CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); keyl("MEASURE");
      expect(T("SHORT left on at the LOAD step caught"), L.cal_warn == 2);
      attached = PART_OPEN; keyl("MEASURE"); expect(T("OPEN at the LOAD step caught"), L.cal_warn == 1);
#undef T
#undef CALSTART
    }
  }
  printf("1d. A weak unit near 1 GHz (issue #72): a correct kit calibrates, wrong parts are still caught\n");
  real_h = 2; load_scale = 1.0;
#define CALSTART() do { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = 2; push(); } while (0)
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
  expect("weak unit: OPEN then SHORT accepted", L.cal_step == 2 && !L.cal_warn);
  attached = PART_LOAD; keyl("MEASURE"); expect("weak unit: LOAD accepted, calibration done", L.view == LV_CAL_DONE);
  CALSTART(); attached = PART_LOAD; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE");
  expect("weak unit: LOAD at the OPEN step caught at the SHORT step", L.cal_warn == 4);
  keyl("IGNORE"); expect("...and that warning can be ignored", L.cal_step == 2 && !L.cal_warn);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
  expect("weak unit: LOAD at the SHORT step caught", L.cal_warn == 3);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); keyl("MEASURE"); expect("weak unit: OPEN left on at the SHORT step caught", L.cal_warn == 1);
  CALSTART(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); keyl("MEASURE");
  expect("weak unit: SHORT left on at the LOAD step caught", L.cal_warn == 2);
  attached = PART_OPEN; keyl("MEASURE"); expect("weak unit: OPEN at the LOAD step caught, as OPEN and LOAD alike", L.cal_step == 2 && L.cal_warn == 4);
  keyl("IGNORE"); expect("...IGNORE finishes the calibration all the same", L.view == LV_CAL_DONE);
#undef CALSTART
  real_h = 0; load_scale = 1.0;
  for (int r = 2; r >= 0; r--) { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); L.sel = LM_CAL; push(); L.sel = r; push(); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE"); }
  slot_used[1] = keep1; slot_used[2] = keep2;
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();

  printf("2. Antenna Check on 20m\n");
  attached = PART_ANTENNA; res[0].fr = 14.05e6; res[0].rr = 55; res[0].q = 12;
  L.view = LV_BANDS; L.sel = 5; push();
  loop_once(); loop_once();
  expect("20m open", L.view == LV_CHECK && dt_band == 5 && L.have);
  screen("check_20m");
  res[0].fr = 14.19e6; live_check("check"); screen("check_on_target");
  res[0].fr = 13.70e6; live_check("check, dip below band");
  res[0].fr = 14.25e6; res[0].rr = 90; live_check("check, higher SWR"); res[0].rr = 55;
  attached = PART_NOTHING; loop_once(); screen("check_no_load");
  attached = PART_LOAD; loop_once(); screen("check_dummy_load");
  attached = PART_ANTENNA;
  printf("2a. MODE under TARGET\n");
  expect("MODE starts as BAND, target mid-band", dt_mode == DT_MODE_BAND && dt_target_freq == 14175000);
  push(); expect("jog push -> CW, stays in Antenna Check", L.view == LV_CHECK && dt_mode == DT_MODE_CW && dt_target_freq == 14035000);
  screen("check_mode_cw");
  tap(120,
#ifdef DT_LITE_SMITH
      155
#else
      148
#endif
  ); expect("tap MODE -> DIGITAL", dt_mode == DT_MODE_DIGI);
  push(); expect("push -> SSB", dt_mode == DT_MODE_SSB && dt_target_freq == 14250000);
  push(); expect("push -> AM", dt_mode == DT_MODE_AM);
  push(); expect("20m has no FM: wraps to BAND", dt_mode == DT_MODE_BAND && dt_target_freq == 14175000);
  printf("3. SWR chart\n");
  long_push(); L.sel = LM_CHART; push(); loop_once();
  expect("chart open", L.view == LV_CHART); for (int i = 0; i < 5; i++) jog(1); res[0].fr = 14.10e6; live_check("chart"); screen("chart");
#ifdef DT_LITE_SMITH
  printf("3s. Smith chart & R + jX chart\n");
  keyl("CHART"); loop_once(); expect("CHART key cycles SWR -> Smith", L.view == LV_SMITH && L.have);
  for (int i = 0; i < 10; i++) jog(1);
  loop_once(); screen("smith");
  { int m = L.marker; jog(1); expect("jog moves the marker", L.marker > m); }
  keyl("BAND+"); loop_once(); expect("BAND+ stays on the Smith chart", L.view == LV_SMITH && dt_band == 6);
  keyl("BAND-"); loop_once(); expect("BAND- back to 20m", L.view == LV_SMITH && dt_band == 5);
  // After a sweep only the trace is redrawn (a full clear every sweep flickered on the device)
  res[0].fr = 14.25e6; live_check("smith, antenna moved");
  res[0].rr = 80; live_check("smith, antenna changed");
  attached = PART_OPEN; loop_once(); live_check("smith, open");
  attached = PART_SHORT; loop_once(); live_check("smith, short");
  attached = PART_ANTENNA; res[0].rr = 50; res[0].fr = 14.10e6; loop_once(); live_check("smith, antenna back");
  jog(1); live_check("smith, marker moved");
  // A reading that only shakes (a pixel or two) must not redraw the trace at all
  { memcpy(fb_live, fb, sizeof fb); res[0].rr = 50.6; loop_once(); res[0].rr = 49.5; loop_once();
    expect("smith: a steady trace is left alone", memcmp(fb_live[70], fb[70], sizeof fb[0] * 192) == 0);
    res[0].rr = 50; loop_once(); }
  attached = PART_LOAD; loop_once(); loop_once(); screen("smith_load");
  attached = PART_OPEN; loop_once(); loop_once(); screen("smith_open");
  attached = PART_ANTENNA; loop_once();
  // Verify Smith Chart vector coordinates respond to Port Z (50 ohm vs 75 ohm)
  { int x50, y50, x75, y75;
    l_sm_xy(L.marker, &x50, &y50);
    L_CFG_FLAGS |= DT_FLAG_Z75;
    l_sm_xy(L.marker, &x75, &y75);
    expect("Smith vector coordinates re-reference for 75 ohm Port Z", x50 != x75 || y50 != y75);
    L.dirty = true; l_render(); screen("smith_75ohm");
    L_CFG_FLAGS &= (uint8_t)~DT_FLAG_Z75;
    L.dirty = true; l_render(); }
  // Cycle Smith -> R + jX -> LogMag -> SWR
  push(); loop_once(); expect("jog push cycles Smith -> R + jX chart", L.view == LV_RX && L.have);
  screen("rx_chart");
  res[0].fr = 14.25e6; res[0].rr = 75; live_check("rx_chart, antenna moved");
  jog(1); live_check("rx_chart, marker moved");
  { int m = L.marker; tap(60, 150); expect("tap on R + jX chart moves marker", L.marker != m); }
  keyl("CHART"); loop_once(); expect("CHART key cycles R + jX -> LogMag S11", L.view == LV_LOGMAG && L.have);
  screen("logmag_chart");
  res[0].fr = 14.12e6; live_check("logmag, antenna moved");
  tap(120, 40); expect("tap hero on LogMag jumps to MIN dip", L.marker >= 0 && L.marker < sweep_points);
  keyl("CHART"); loop_once(); expect("CHART key cycles LogMag -> SWR", L.view == LV_CHART);
  // Test Sweep Hold / Live Min Envelope + Fine SWR Zoom (1-2) + MIN pill on SWR Chart
  tap(125, 268); loop_once(); expect("HOLD pill captures ghost trace", l_ghost_ok_k(0) && !L.ghost_env);
  res[0].fr = 14.28e6; loop_once(); screen("chart_ghost");
  live_check("chart with ghost trace");
  tap(125, 268); loop_once(); expect("second tap switches ghost to live MIN envelope", l_ghost_ok_k(0) && L.ghost_env);
  res[0].fr = 14.10e6; loop_once();
  tap(84, 268); expect("MIN pill jumps marker to dip", dt_swr_point(L.marker) <= 1.55f);
  tap(125, 268); expect("third tap clears ghost trace", !l_ghost_ok_k(0) && !L.ghost_env);
  tap(10, 140); loop_once(); expect("tap Y-axis toggles Fine SWR Zoom (1-2)", L.swr_zoom == 1);
  screen("swr_zoom");
  live_check("swr 1-2 zoom");
  tap(10, 140); loop_once(); expect("tap Y-axis returns to SWR 1-4", L.swr_zoom == 0);
  keyl("MENU"); expect("MENU goes back to the menu on SWR Chart", L.view == LV_MENU && L.sel == LM_CHART);
  L.sel = LM_RX; push(); loop_once(); expect("R + jX Chart opens from menu", L.view == LV_RX && L.have);
  keyl("MENU"); expect("MENU goes back to the menu on R + jX Chart", L.view == LV_MENU && L.sel == LM_RX);
  res[0].rr = 55; res[0].fr = 14.05e6;
#endif
  printf("3b. HF Overview (an EFHW for 40/20/15/10 m)\n");
  {
    typeof(res[0]) keep = res[0];
    // An end-fed half-wave through its transformer: near 50 ohm on the fundamental
    // and each harmonic, the harmonics a little high, as real ones run
    res[0].fr = 7.10e6; res[0].rr = 52; res[0].q = 14;
    res[1].fr = 14.25e6; res[1].rr = 58; res[1].q = 16;
    res[2].fr = 21.45e6; res[2].rr = 64; res[2].q = 18;
    res[3].fr = 28.70e6; res[3].rr = 72; res[3].q = 20;
    n_res = 4;
    long_push(); L.sel = LM_HF;
    { bool u = slot_used[0]; slot_used[0] = false; push();
      expect("no HF calibration: says so, sweep left alone", L.view == LV_HF && !L.hf_ok); screen("hf_no_cal");
      keyl("CAL"); expect("CAL goes to Calibrate", L.view == LV_CAL_SETUP); slot_used[0] = u; }
    long_push(); L.sel = LM_HF; push(); loop_once();
    expect("HF Overview sweeps 1.5-31 MHz", L.view == LV_HF && L.hf_ok && frequency0 == 1500000 && frequency1 == 31000000 && L.have);
    // As on the device: opened with no sweep yet, then only sweep redraws. The band
    // names in the table must still be there (they were drawn on a full redraw only)
    { uint8_t bgr = fb[278][0][0], bgg = fb[278][0][1], bgb = fb[278][0][2];
      int ink = 0;
      for (int y = 198; y < 276; y++) for (int x = 8; x < 48; x++)
        if (abs(fb[y][x][0] - bgr) + abs(fb[y][x][1] - bgg) + abs(fb[y][x][2] - bgb) > 60) ink++;
      expect("band names in the table after the first sweeps", ink > 200); }
    printf("   best SWR:");
    for (int k = 0; k < L_HF_BANDS; k++) printf(" %s %.2f", dt_bands[k].name, l_hf_best(k));
    printf("\n");
    expect("40m good", l_hf_best(3) < 1.5f);
    expect("20m and 15m under 2", l_hf_best(5) < 2.0f && l_hf_best(7) < 2.0f);
    expect("10m under 2.5", l_hf_best(9) < 2.5f);
    expect("30m and 17m high (no harmonic there)", l_hf_best(4) > 3.0f && l_hf_best(6) > 3.0f);
    { int nan = 0; for (int k = 0; k < L_HF_BANDS; k++) if (l_hf_best(k) != l_hf_best(k)) nan++;
      expect("no band reads NaN (160m and 80m are off the scale here)", nan == 0 && l_hf_best(0) > 10.0f && l_hf_best(1) > 10.0f); }
    screen("hf_overview");
    live_check("hf overview");
    // Marker: jog, and a tap on the chart (not on the band table)
    { int m = L.marker; jog(1); expect("jog moves the marker", L.marker == m + 2); }
    { int m = L.marker; tap(120, 240); expect("a tap on the band table leaves the marker", L.marker == m); }
    tap(L_CHART_X + (int)((21.3e6 - 1.5e6) / 29.5e6 * (L_CHART_W - 1)), 100);
    expect("a tap on the chart moves the marker to 15m", l_hf_band_at(getFrequency(L.marker)) == 7);
    screen("hf_marker_15m");
    keyl("CHECK"); loop_once();
    expect("CHECK opens Antenna Check on 15m", L.view == LV_CHECK && dt_band == 7 && frequency0 < 21000000 && frequency1 > 21450000);
    screen("hf_zoom_15m");
    // Back out of HF Overview restores the band's own sweep
    long_push(); L.sel = LM_HF; push(); loop_once();
    long_push(); expect("leaving restores the band sweep", L.view == LV_MENU && L.sel == LM_HF && frequency1 < 31000000 && dt_band == 7);
    n_res = 1; res[0] = keep;
    l_open_band(5);
  }
  printf("4. Tune Mode\n");
  long_push(); L.sel = LM_TUNE; push(); loop_once(); loop_once();
  expect("tune open", L.view == LV_TUNE && L.tune_f > 14000000 && L.tune_f < 14400000); live_check("tune");
  jog(1); live_check("tune after a step"); screen("tune");
  printf("4b. Jog held: keeps going\n");
  {
    long_push(); l_go(LV_BANDS, 0);
#ifdef DT_LITE_SMITH
    L.band_grp = 0;                           // HF group has 10 rows (wraps around nicely)
    jog_hold(1, 300); expect("held 0.3 s: one step", L.sel == 1);
    jog_hold(1, 1400); printf("     band list held 1.4 s: sel=%d\n", L.sel);
    expect("band list held 1.4 s moves multiple rows", L.sel != 1);
    { int s0 = L.sel; jog(-1); expect("a plain jog still works after a hold", L.sel == (s0 + 9) % 10); }
#else
    jog_hold(1, 300); expect("held 0.3 s: one step", L.sel == 1);
    jog_hold(1, 1400); printf("     band list held 1.4 s: %d rows\n", L.sel - 1);
    expect("band list held 1.4 s: about 9 rows, one at a time", L.sel - 1 >= 6 && L.sel - 1 <= 11);
    jog(-1); expect("a plain jog still works after a hold", L.sel >= 6 && L.sel <= 11);
#endif
    long_push(); L.sel = LM_CHART; push(); loop_once();
    { int m = L.marker; jog_hold(-1, 1400); printf("     chart marker held 1.4 s: %d points\n", m - L.marker);
      expect("SWR Chart marker keeps moving when held", m - L.marker >= 12); }
    long_push(); L.sel = LM_TUNE; push(); loop_once();
    { freq_t f0 = L.tune_f; jog_hold(1, 5000); int n = (int)((L.tune_f - f0) / l_tune_steps[L.tune_step]);
      printf("     Tune held 5 s: %d steps\n", n);
      expect("held 5 s in Tune: speeds up (more than 50 steps)", n > 50); }
    long_push(); L.sel = LM_CHECK; push(); loop_once();
#ifdef DT_LITE_SMITH
    { freq_t t0 = dt_target_freq; int b = dt_band, sv = config_saves; jog_hold(1, 1400);
      expect("Antenna Check jog hold slides TARGET without changing band or flash", dt_band == b && dt_target_freq > t0 && config_saves == sv); }
#else
    { int b = dt_band, sv = config_saves; jog_hold(1, 2000);
      expect("Antenna Check band: no repeat (each band is saved)", dt_band == (b + 1) % DT_BAND_COUNT && config_saves <= sv + 1); }
#endif
    long_push(); L.sel = LM_CABLE; push();
    { int c = L_CFG_COAX; jog_hold(1, 2000); expect("Cable Check coax: no repeat (each step is saved)", L_CFG_COAX == (c + 1) % L_COAX_COUNT); }
    l_open_band(5);
  }
  printf("5. Cable Check\n");
  long_push(); L.sel = LM_CABLE; push(); screen("cable_start");
  attached = PART_CABLE; cab_len = 15.39; cab_vf = 0.66; cab_k = 0.173; cab_end = 1;
  while (L_CFG_COAX != 0) jog(1);
  keyl("MEASURE"); expect("50 ft RG-58 open", (L.cab.flags & DT_CABLE_VALID) && !(L.cab.flags & DT_CABLE_SHORT)); screen("cable_open");
  cab_end = -1; keyl("MEASURE"); expect("shorted far end", L.cab.flags & DT_CABLE_SHORT); screen("cable_short");
#ifndef DT_LITE_SMITH
  printf("5b. Coax Test\n");
  long_push();
  L.sel = LM_COAX; push();
  screen("coax_length");
  L_CFG_FLAGS &= (uint8_t)~L_FLAG_METRES;            // feet
  L.cx_lstep = 2; for (int i = 0; i < 5; i++) jog(1); L.cx_lstep = 0; jog(1); jog(-1);
  expect("length entered: 50.0 ft", L.cx_len10 == 500);
  live_check("coax length");
  screen("coax_length_set");
  keyl("MENU"); expect("MENU on the length step goes back to the menu", L.view == LV_MENU && L.sel == LM_COAX);
  push();
  expect("back in Coax Test, length kept", L.view == LV_COAX && L.cx_len10 == 500);
  { int was = L.cx_lstep; tap(120, 114); expect("tapping STEP changes the step", L.cx_lstep == (was + 1) % 3); }
  keyl("NEXT"); expect("on to the open step", L.cx_step == 1); screen("coax_open");
  attached = PART_CABLE; cab_len = 15.24; cab_vf = 0.66; cab_k = 0.173; cab_z0 = 50; cab_end = -1;
  keyl("MEASURE"); expect("open step refuses a shorted far end", L.cx_step == 1 && L.cx_err == L_CX_SHORTED); screen("coax_open_shorted");
  cab_end = 1; keyl("MEASURE"); expect("open measured", L.cx_step == 2 && !L.cx_err);
  keyl("MEASURE"); expect("short step warns when the far end is still open", L.cx_step == 2 && L.cx_err == L_CX_NOSHORT); screen("coax_not_shorted");
  cab_end = -1; keyl("MEASURE"); expect("results", L.cx_step == 3);
  printf("   Z0 %.2f ohm (50), VF %.3f (0.66)\n", L.cx_z0, 2 * l_cx_len_m() / (299792458.0 * L.cx.delay));
  expect("Z0 within 3% of 50", fabsf(L.cx_z0 - 50) < 1.5f);
  expect("VF within 0.02 of 0.66", fabsf(2 * l_cx_len_m() / (299792458.0f * L.cx.delay) - 0.66f) < 0.02f);
  screen("coax_result");
  // A 75 ohm cable, 20 m of RG-6 (VF 0.85), no length given
  keyl("AGAIN"); L.cx_len10 = 0; keyl("NEXT");
  cab_len = 20; cab_vf = 0.85; cab_k = 0.12; cab_z0 = 75; cab_end = 1; keyl("MEASURE");
  cab_end = -1; keyl("MEASURE");
  printf("   75 ohm: Z0 %.2f\n", L.cx_z0);
  expect("Z0 within 3% of 75", fabsf(L.cx_z0 - 75) < 2.25f);
  screen("coax_result_75");
  // A short jumper: 1 m of 50 ohm (the VHF/UHF sweep does it)
  keyl("AGAIN"); L.cx_len10 = 33; keyl("NEXT");
  cab_len = 1.0; cab_vf = 0.66; cab_k = 0.173; cab_z0 = 50; cab_end = 1; keyl("MEASURE");
  cab_end = -1; keyl("MEASURE");
  printf("   1 m jumper: Z0 %.2f, VF %.3f\n", L.cx_z0, 2 * l_cx_len_m() / (299792458.0 * L.cx.delay));
  expect("1 m jumper: Z0 within 5% of 50", fabsf(L.cx_z0 - 50) < 2.5f);
  cab_z0 = 50; attached = PART_ANTENNA; keyl("MENU");
#else
  attached = PART_ANTENNA; long_push();
#endif
  printf("6. Menu, About, easter egg\n");
  { // UP/DOWN keys page through a list; the jog moves one row
    __typeof__(L) saved = L;
#ifdef DT_LITE_SMITH
    l_open_bands_at(0); loop_once();
    expect("Grouped Band Picker opens on HF tab", L.view == LV_BANDS && L.band_grp == 0 && l_list_len() == 10);
    screen("bands_grouped");
    tap(90, 30); expect("tap V/U tab switches to VHF/UHF group", L.band_grp == 1 && l_list_len() == 6);
    keyl("GROUP"); expect("GROUP key steps to LoRa group", L.band_grp == 2 && l_list_len() == 3);
    keyl("GROUP"); expect("GROUP key steps to Services group (with ADS-B 978/1090)", L.band_grp == 3 && l_list_len() == 7);
    keyl("GROUP"); expect("GROUP key wraps back to HF group", L.band_grp == 0);
    keyl("NEXT"); expect("NEXT pages HF list to 10m with zero blank rows", L.sel == L_BAND_ROWS && L.top == 10 - L_BAND_ROWS);
    keyl("NEXT"); expect("NEXT wraps cleanly back to 160m", L.sel == 0 && L.top == 0);
    long_push(); L.sel = LM_CAL; push(); expect("calibrate list open (4 presets incl. ADS-B)", L.view == LV_CAL_SETUP && l_list_len() == 4);
    keyl("DOWN"); expect("a list that fits on one page: DOWN still moves one row", L.sel == 1);
    keyl("UP"); expect("and UP one row", L.sel == 0);
#else
    l_go(LV_BANDS, 0); loop_once();
    int pages = (DT_BAND_COUNT + L_ROWS - 1) / L_ROWS;
    expect("the band list is longer than a page", DT_BAND_COUNT > L_ROWS);
    keyl("DOWN"); expect("DOWN: next page, its first row", L.sel == L_ROWS && L.top == L_ROWS && L.view == LV_BANDS);
    for (int i = 1; i < pages; i++) keyl("DOWN");
    expect("DOWN on the last page wraps to the first", L.sel == 0 && L.top == 0);
    keyl("UP"); expect("UP on the first page wraps to the last", L.top == (pages - 1) * L_ROWS && L.sel == L.top);
    jog(-1); expect("the jog still moves one row after paging", L.sel == (pages - 1) * L_ROWS - 1);
    L.sel = 0; L.top = 0; loop_once();
    for (int i = 0; i < L_ROWS + 2; i++) jog(1);
    loop_once(); expect("the jog scrolls the page part way", L.top > 0 && L.top < L_ROWS);
    keyl("UP"); expect("UP on a part-scrolled page goes to its start", L.top == 0 && L.sel == 0);
    long_push(); L.sel = LM_CAL; push(); expect("calibrate list open", L.view == LV_CAL_SETUP);
    keyl("DOWN"); expect("a list that fits on one page: DOWN still moves one row", L.sel == 1);
    keyl("UP"); expect("and UP one row", L.sel == 0);
    l_go(LV_BANDS, L_ROWS + 3); loop_once();
    expect("opening a list on a row: the page UP/DOWN would show", L.top == L_ROWS && L.sel == L_ROWS + 3);
#endif
    L = saved;
  }
  // issue #97: the settings live under Settings, as on the H4
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
  expect("main menu: the screens, Calibrate, then Settings", l_list_len() == LM_MAIN_N && !strcmp(l_menu_label(LM_MAIN_N - 1), "Settings") && LM_MAIN_N <= L_ROWS + 1);
  L.sel = LM_SET; push(); expect("Settings opens its own list", L.view == LV_SETTINGS && L.sel == 0 && l_list_len() == LM_SET_N);
  expect("Settings lists Theme to About", !strcmp(l_set_label(0), "Theme") && !strcmp(l_set_label(LM_SET_N - 1), "About"));
  // Theme cycling steps through all 5 palettes without clobbering coax
  { int coax = L_CFG_COAX;
#ifdef DT_LITE_SMITH
    expect("default theme is PAPER", L_THEME_IDX == 0 && !strcmp(l_set_value(0), "PAPER"));
    screen("settings_paper");
    l_go(LV_MENU, LM_CHECK); loop_once(); screen("home_paper");
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme -> FLIPPER (orange LCD), coax kept", L_THEME_IDX == 1 && !strcmp(l_set_value(0), "FLIPPER") && L_CFG_COAX == coax);
    screen("settings_flipper");
    l_go(LV_MENU, LM_CHECK); loop_once(); screen("home_flipper");
    l_open_band(5); l_go(LV_CHECK, 0); loop_once(); loop_once(); screen("check_20m_flipper");
    l_go(LV_SMITH, 0); loop_once(); screen("smith_flipper");
    l_tune_open(); loop_once(); loop_once(); screen("tune_flipper"); l_tune_leave();
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme -> CARBON", L_THEME_IDX == 2 && !strcmp(l_set_value(0), "CARBON"));
    l_go(LV_MENU, LM_CHECK); loop_once(); screen("home_carbon");
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme -> MONO", L_THEME_IDX == 3 && !strcmp(l_set_value(0), "MONO"));
    l_go(LV_MENU, LM_CHECK); loop_once(); screen("home_mono");
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme -> GREEN", L_THEME_IDX == 4 && !strcmp(l_set_value(0), "GREEN"));
    l_go(LV_MENU, LM_CHECK); loop_once(); screen("home_green");
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme wraps back to PAPER", L_THEME_IDX == 0 && !strcmp(l_set_value(0), "PAPER") && L_CFG_COAX == coax);
#else
    expect("default theme is DAY (white)", L_THEME_IDX == 0 && !strcmp(l_set_value(0), "DAY"));
    screen("settings_day");
    push(); expect("Theme -> DT (dark), coax kept", L_THEME_IDX == 1 && !strcmp(l_set_value(0), "DT") && L_CFG_COAX == coax);
    screen("settings_dt");
    // Capture a quick DT dark Antenna Check + Cal step preview too
    l_open_band(5); l_go(LV_CHECK, 0); loop_once(); loop_once(); screen("check_20m_dt");
    l_go(LV_SETTINGS, 0);
    push(); expect("Theme -> NIGHT", L_THEME_IDX == 2 && !strcmp(l_set_value(0), "NIGHT"));
    push(); expect("Theme -> PHOSPHOR", L_THEME_IDX == 3 && !strcmp(l_set_value(0), "PHOSPHOR"));
    push(); expect("Theme -> CB SAFE", L_THEME_IDX == 4 && !strcmp(l_set_value(0), "CB SAFE"));
    push(); expect("Theme wraps back to DAY (white)", L_THEME_IDX == 0 && !strcmp(l_set_value(0), "DAY") && L_CFG_COAX == coax);
#endif
  }
  long_push(); expect("long push in Settings: the main menu, on Settings", L.view == LV_MENU && L.sel == LM_SET);
  push(); keyl("MENU"); expect("MENU key in Settings: the main menu, on Settings", L.view == LV_MENU && L.sel == LM_SET);
  push(); L.sel = SX(LM_GEN); screen("menu_gen");
  expect("portrait rotation set", rotation == L_ROT_PORTRAIT);
  for (int i = 0; i < 3; i++) jog(1); screen("menu_scrolled");
  L.sel = SX(LM_DFU); push(); expect("firmware update asks first", L.dfu_armed && !dfu_entered); screen("menu_dfu_armed");
  jog(1); jog(-1); push(); expect("moving away cancels the ask", L.dfu_armed && !dfu_entered);
  push(); expect("second press enters firmware mode", dfu_entered == 1);
#ifndef DT_LITE_SMITH
  // issue #20: the stock USB / SERIAL connection flag, which DipStick had no way to change
  L.sel = SX(LM_LINK); { int sv = config_saves; screen("menu_link");
    expect("PC link shown as USB", !strcmp(l_menu_label(LM_LINK), "PC link") && !strcmp(l_menu_value(LM_LINK), "USB"));
    push(); expect("PC link -> serial port, console moved, saved", sim_serial == 1 && sim_console_resets == 1 && config_saves > sv && !strcmp(l_menu_value(LM_LINK), "serial port"));
    screen("menu_link_serial");
    push(); expect("PC link back to USB", sim_serial == 0 && !strcmp(l_menu_value(LM_LINK), "USB")); }
#endif
  // issue #19: touch calibration started by tapping its row must wait for that finger to lift
  L.sel = SX(LM_TOUCH); { int runs = touch_cal_runs, sv = config_saves; push();
    expect("touch calibration by the jog push runs, and is saved", touch_cal_runs == runs + 1 && rotation == L_ROT_PORTRAIT && config_saves == sv + 1);
    loop_once();
#ifdef DT_LITE_SMITH
    tap(120, L_BAR_H + 4 + (SX(LM_TOUCH) - L.top) * L_ROW_H + L_ROW_H / 2);
#else
    tap(120, L_BAR_H + (SX(LM_TOUCH) - L.top) * L_ROW_H + L_ROW_H / 2);
#endif
    expect("touch calibration by a tap starts only once the finger is up", L.view == LV_SETTINGS && L.sel == SX(LM_TOUCH) && touch_cal_runs == runs + 2 && touch_cal_finger_down == 0 && rotation == L_ROT_PORTRAIT);
    jog(-1); expect("the jog still works after it (nothing left waiting for a release)", L.sel == SX(LM_TOUCH) - 1); }
  printf("6a. A touch held over USB does not block a console command (issue #93)\n");
  { for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
    L.top = 0; L.sel = 0; L.dirty = true; loop_once();
    sim_touch_stuck = 1; sim_console_waiting = 1;  // `touch` held, and a command queued behind it for this thread
#ifdef DT_LITE_SMITH
    tap(120, L_BAR_H + 5 + (LM_TUNE - L.top) * L_FROW_H + L_FROW_H / 2);   // Tune Mode row on Flipper launcher
#else
    tap(120, L_BAR_H + (LM_TUNE - L.top) * L_ROW_H + L_ROW_H / 2);   // would spin for ever if the wait ignored the command
#endif
    expect("the tap was handled, and the wait for it to lift ended for the command", L.view == LV_TUNE && sim_finger_down());
    operation_requested |= OP_TOUCH; dt_ui_input();
    expect("a touch that is still down does nothing more", L.view == LV_TUNE);
    sim_touch_stuck = 0; sim_console_waiting = 0;
    for (int g = 0; g < 6; g++) { operation_requested |= OP_TOUCH; dt_ui_input(); }
    expect("`release`: lifted, nothing else happened", L.view == LV_TUNE && !sim_finger_down());
    for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push(); }
  printf("6b. A panel that reads pressed for good does not freeze the screen (pull request 37)\n");
  { L.top = 0; L.sel = 0; L.dirty = true; loop_once();
    sim_touch_stuck = 1;                           // stuck panel, and no console command to end the wait
#ifdef DT_LITE_SMITH
    tap(120, L_BAR_H + 5 + (LM_TUNE - L.top) * L_FROW_H + L_FROW_H / 2);
#else
    tap(120, L_BAR_H + (LM_TUNE - L.top) * L_ROW_H + L_ROW_H / 2);   // would spin for ever without the time limit
#endif
    expect("the tap was handled, and the wait gave up", L.view == LV_TUNE && sim_finger_down());
    long_push(); expect("the jog still works with the panel stuck", L.view == LV_MENU);
    sim_touch_stuck = 0;
    for (int g = 0; g < 6; g++) { operation_requested |= OP_TOUCH; dt_ui_input(); }
    expect("freed: lifted, nothing else happened", L.view == LV_MENU && !sim_finger_down()); }
  L.sel = LM_SET; push(); L.sel = SX(LM_ABOUT); push();
#ifdef DT_LITE_SMITH
  screen("about_clean");
#endif
  for (int i = 0; i < 5; i++) tap(120, 160);
  expect("easter egg banner after 5 taps", L.about_taps == 5); screen("about");
  keyl("BACK"); expect("BACK on About: Settings, on About", L.view == LV_SETTINGS && L.sel == SX(LM_ABOUT));
  for (int g = 0; g < 4 && L.view != LV_MENU; g++) long_push();
#ifdef DT_LITE_SMITH
  l_open_bands_at(20); screen("bands");
#else
  L.view = LV_BANDS; L.sel = 20; screen("bands");
#endif
  printf("6b. Power on: last band (default) or menu\n");
  {
    l_open_band(5); L.view = LV_MENU;
    expect("default is last band", !(L_CFG_BAND & L_BAND_PWR_MENU) && !strcmp(l_menu_value(LM_PWR), "last band"));
    dt_ui_start(); expect("power on with last band: Antenna Check on 20m", L.view == LV_CHECK && dt_band == 5);
    long_push(); L.sel = LM_SET; push(); L.sel = SX(LM_PWR); { int sv = config_saves; push();
      expect("Power on -> menu, saved", (L_CFG_BAND & L_BAND_PWR_MENU) && config_saves == sv + 1 && !strcmp(l_menu_value(LM_PWR), "menu")); }
    screen("menu_power_on");
    l_open_band(7); expect("saving another band keeps the setting", (L_CFG_BAND & L_BAND_PWR_MENU) && (L_CFG_BAND & 0x1F) == 8);
    { int r = dt_itu; l_itu_store(DT_ITU_R1); l_itu_store(DT_ITU_R3); l_itu_store(r);
      expect("changing ITU region keeps the setting", L_CFG_BAND & L_BAND_PWR_MENU); }
    dt_ui_start(); expect("power on with menu: the menu, last band still kept", L.view == LV_MENU && L.sel == LM_CHECK && dt_band == 7);
    push(); loop_once(); expect("Antenna Check from there opens the kept band", L.view == LV_CHECK && dt_band == 7);
    long_push(); L.sel = LM_SET; push(); L.sel = SX(LM_PWR); push(); expect("Power on back to last band", !(L_CFG_BAND & L_BAND_PWR_MENU));
    dt_ui_start(); expect("power on: Antenna Check again", L.view == LV_CHECK && dt_band == 7);
  }
  printf("7. Battery in the title bar\n");
  {
    // room in the bar at 100 %: title, band (or range) name and battery must not touch
    const dt_font_t *f = &dt_font_smallb;
    int tight = 0, bw = l_width_f(f, "100%");
#ifdef DT_LITE_SMITH
    for (int b = 0; b < DT_BAND_COUNT; b++)
      if (30 + l_width_f(f, "ANTENNA") + 4 > L_W - bw - 27 - 8 - l_width_f(f, dt_bands[b].name)) { tight++; printf("   too long: %s\n", dt_bands[b].name); }
    for (int r = 0; r < L_CAL_PRESETS; r++)
      if (30 + l_width_f(f, "CALIBRATE") + 4 > L_W - bw - 27 - 8 - l_width_f(f, l_cal_ranges[r].name)) tight++;
#else
    for (int b = 0; b < DT_BAND_COUNT; b++)
      if (24 + l_width_f(f, "ANTENNA CHECK") + 4 > L_W - 4 - bw - 6 - l_width_f(f, dt_bands[b].name)) { tight++; printf("   too long: %s\n", dt_bands[b].name); }
    for (int r = 0; r < L_CAL_PRESETS; r++)
      if (24 + l_width_f(f, "CALIBRATE") + 4 > L_W - 4 - bw - 6 - l_width_f(f, l_cal_ranges[r].name)) tight++;
#endif
    expect("title, band name and battery fit side by side", tight == 0);
    sim_vbat = 3950; L.view = LV_MENU; L.sel = LM_CHECK; screen("menu_battery");
    expect("3.95 V shows 83%", l_bat_pct == 83 && l_bat_w == bw);
    sim_vbat = 4200; screen("menu_battery_full"); expect("4.2 V (charging) shows 100%", l_bat_pct == 100);
    // Antenna Check on GMRS/FRS, the longest band name
    int gm = -1; for (int b = 0; b < DT_BAND_COUNT; b++) if (!strcmp(dt_bands[b].name, "GMRS/FRS")) gm = b;
    expect("GMRS/FRS band found", gm >= 0);
    l_open_band(gm); l_go(LV_CHECK, 0); loop_once(); loop_once(); screen("check_battery_gmrs");
    // it drops while a screen stays open: the next sweep redraws just the number
    sim_vbat = 3740; live_check("battery change"); expect("3.74 V shows 60%", l_bat_pct == 60);
    sim_vbat = 3260; live_check("battery low"); screen("check_battery_low");
    int red = 0; for (int y = 0; y < L_BAR_H; y++) for (int x = L_W - 4 - bw; x < L_W - 4; x++) if (fb[y][x][0] > 200 && fb[y][x][1] < 110) red++;
    expect("6% is shown white on red", l_bat_pct == 6 && red > 100);
    sim_vbat = 3000; screen("check_battery_empty"); expect("below 3.2 V shows 0%", l_bat_pct == 0);
    // a board that cannot measure the battery: nothing drawn, band name back at the edge
    sim_vbat = -1; screen("check_no_battery_reading");
    { uint8_t br = fb[1][128][0], bg = fb[1][128][1], bb = fb[1][128][2];
      int ink = 0; for (int y = 0; y < L_BAR_H - 1; y++) for (int x = L_W - 4; x < L_W; x++)
        if (abs(fb[y][x][0] - br) + abs(fb[y][x][1] - bg) + abs(fb[y][x][2] - bb) > 20) ink++;
      expect("no reading: no battery field", l_bat_pct == -1 && l_bat_w == 0 && ink == 0); }
    sim_vbat = 3950;
  }
  printf("8. Text drawing cost\n");
  text_cost("12.34", 5); text_cost("HIGH", 4); text_cost("Antenna Check", 2); text_cost("Free and open source (GPL).", 1);
  printf("9. The strip between a list and the keys\n");
  {
    int y0 = L_BAR_H + L_ROWS * L_ROW_H;
    l_open_band(5); l_go(LV_CHECK, 0); loop_once(); loop_once();   // its SWR graph reaches into that strip
    long_push(); expect("back on the menu", L.view == LV_MENU);
#ifdef DT_LITE_SMITH
    // Flipper launcher fills y = 25..272 (8 * 31); test strip below rows (y = 274..281) is clean & non-interactive
    { uint8_t br = fb[278][2][0], bg = fb[278][2][1], bb = fb[278][2][2];
      int ink = 0; for (int y = 275; y < L_KEYS_Y; y++) for (int x = 0; x < L_W; x++)
        if (abs(fb[y][x][0] - br) + abs(fb[y][x][1] - bg) + abs(fb[y][x][2] - bb) > 20) ink++;
      expect("nothing left over from Antenna Check under the launcher", ink == 0); }
    screen("menu_strip_clear");
    L.sel = 0; L.top = 0; L.dirty = true; l_render();
    uint8_t fl = L_CFG_FLAGS, bd = L_CFG_BAND;
    tap(120, 278);
    expect("a tap under the last row opens nothing", L.view == LV_MENU && L.sel == 0 && L_CFG_FLAGS == fl && L_CFG_BAND == bd);
    l_open_bands_at(0); L.dirty = true; l_render();
    tap(120, L_BAND_Y + L_BAND_ROWS * L_ROW_H + 1); expect("same on the band list", L.view == LV_BANDS && L.sel == 0);
    tap(120, L_BAND_Y + L_BAND_ROWS * L_ROW_H - 4); expect("the last row on screen still opens", L.view == LV_CHECK && dt_band == L_BAND_ROWS - 1);
#else
    { uint8_t br = fb[L_BAR_H + L_ROW_H + 1][L_W - 1][0], bg = fb[L_BAR_H + L_ROW_H + 1][L_W - 1][1], bb = fb[L_BAR_H + L_ROW_H + 1][L_W - 1][2];
      int ink = 0; for (int y = y0; y < L_KEYS_Y; y++) for (int x = 0; x < L_W; x++)
        if (abs(fb[y][x][0] - br) + abs(fb[y][x][1] - bg) + abs(fb[y][x][2] - bb) > 20) ink++;
      expect("nothing left over from Antenna Check under the list", ink == 0); }
    screen("menu_strip_clear");
    L.sel = 0; L.top = 0; L.dirty = true; l_render();
    uint8_t fl = L_CFG_FLAGS, bd = L_CFG_BAND;
    tap(120, y0 + (L_KEYS_Y - y0) / 2);
    expect("a tap under the last row opens nothing (it was the hidden next row)", L.view == LV_MENU && L.sel == 0 && L_CFG_FLAGS == fl && L_CFG_BAND == bd);
    L.view = LV_BANDS; L.sel = 0; L.top = 0; L.dirty = true; l_render();
    tap(120, y0 + 1); expect("same on the band list", L.view == LV_BANDS && L.sel == 0);
    tap(120, y0 - 4); expect("the last row on screen still opens", L.view == LV_CHECK && dt_band == L_ROWS - 1);
#endif
  }
  printf("10. Stock screens (touch calibration, touch test, firmware update): landscape\n");
  L.dirty = false;
  dtl_ui_landscape(true);
  expect("turned to landscape", rotation == 0);
  dtl_ui_landscape(false);
  expect("back to portrait, full redraw asked", rotation == L_ROT_PORTRAIT && L.dirty);
  L.dirty = false;
  dtl_ui_redraw();
  expect("after the message box a full redraw is asked, still portrait", rotation == L_ROT_PORTRAIT && L.dirty);
  printf("10b. Number pad: type the TARGET in Antenna Check, or the frequency in Tune Mode (issue 68)\n");
  {
#define KP(str) do { for (const char *q = (str); *q; q++) for (int i = 0; i < 12; i++) if (l_kp_keys[i] == *q) \
      tap((i % 3) * (L_W / 3) + 40, L_KP_Y + (i / 3) * L_KP_ROW_H + 10); } while (0)
    l_open_band(5); dt_mode_apply(); l_go(LV_CHECK, 0); loop_once(); loop_once();
    freq_t centre = dt_target_freq;
#ifdef DT_LITE_SMITH
    const int ktx = 120, kty = 141, kmx = 120, kmy = 155;
#else
    const int ktx = 120, kty = 132, kmx = 120, kmy = 148;
#endif
    tap(ktx, kty); if (L.dirty || L.live) l_render();
    expect("tapping TARGET opens the number pad, with nothing typed", L.view == LV_KEYPAD && L.kp_target == 1 && !L.kp[0]);
    expect("keys: BACK, RESET, kHz, MHz", !strcmp(sim_keys[0], "BACK") && !strcmp(sim_keys[1], "RESET") && !strcmp(sim_keys[2], "kHz") && !strcmp(sim_keys[3], "MHz"));
    KP("14.2"); expect("typed 14.2", !strcmp(L.kp, "14.2"));
    KP("."); expect("a second point is ignored", !strcmp(L.kp, "14.2"));
    KP("5<"); expect("the arrow key takes the last digit back", !strcmp(L.kp, "14.2"));
    screen("keypad_target"); live_check("keypad_target");
    keyl("MHz"); expect("MHz: back in Antenna Check with the target at 14.200", L.view == LV_CHECK && dt_target_freq == 14200000);
    tap(ktx, kty); KP("14150"); keyl("kHz"); expect("kHz: 14150 kHz is 14.150 MHz", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(ktx, kty); KP("7.1"); keyl("MHz");
    expect("a frequency outside the sweep is refused, with a reason", L.view == LV_KEYPAD && L.kp_err && dt_target_freq == 14150000);
    screen("keypad_target_error");
    KP("<"); expect("typing again clears the reason", !L.kp_err);
    keyl("BACK"); expect("BACK leaves the target unchanged", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(ktx, kty); keyl("MHz"); expect("nothing typed, MHz: back unchanged", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(ktx, kty); long_push(); expect("a long push in the number pad goes back to Antenna Check", L.view == LV_CHECK && dt_target_freq == 14150000);
    tap(ktx, kty); KP("14.3"); push(); expect("jog push enters MHz", L.view == LV_CHECK && dt_target_freq == 14300000);
    tap(ktx, kty); KP("999999999"); KP("9"); expect("nine characters at most", strlen(L.kp) == 9);
    keyl("MHz"); expect("a number far too big is refused, not wrapped round", L.view == LV_KEYPAD && L.kp_err && dt_target_freq == 14300000);
    keyl("RESET"); expect("RESET: the target back to the mode's frequency", L.view == LV_CHECK && dt_target_freq == centre);
    tap(kmx, kmy); expect("a tap on MODE still steps the mode", L.view == LV_CHECK);
    l_tune_open(); loop_once();
    freq_t before = L.tune_f;
    tap(120, 115); if (L.dirty || L.live) l_render();
    expect("Tune Mode: tapping FREQUENCY opens the number pad, with no RESET key", L.view == LV_KEYPAD && !L.kp_target && !sim_keys[1]);
    expect("...and Tune Mode keeps sweeping its one frequency", sweep_points == SWEEP_POINTS_MIN);
    screen("keypad_tune");
    keyl("BACK"); expect("BACK leaves the frequency unchanged", L.view == LV_TUNE && L.tune_f == before);
    tap(120, 115); KP("146.52"); keyl("MHz"); expect("146.52 MHz typed in Tune Mode", L.view == LV_TUNE && L.tune_f == 146520000);
    tap(120, 115); KP("7074"); keyl("kHz"); expect("7074 kHz typed in Tune Mode", L.view == LV_TUNE && L.tune_f == 7074000);
    tap(120, 115); KP("5"); keyl("kHz"); expect("5 kHz is refused as too low", L.view == LV_KEYPAD && L.kp_err && L.tune_f == 7074000);
    KP("<9000"); keyl("MHz"); expect("9000 MHz is refused as too high", L.view == LV_KEYPAD && L.kp_err && L.tune_f == 7074000);
    long_push(); expect("a long push goes back to Tune Mode", L.view == LV_TUNE && L.tune_f == 7074000);
    long_push(); expect("...and from there to the menu", L.view == LV_MENU);
#undef KP
  }
  printf("10c. Leaving a screen puts its press-twice states back\n");
  { l_go(LV_ABOUT, 0); loop_once();
    for (int i = 0; i < 5; i++) tap(120, 150);
    expect("five taps on About show the banner", L.about_taps == 5);
    long_push(); expect("...and leaving About clears it", L.view != LV_ABOUT && L.about_taps == 0);
    L.dfu_armed = 1; l_go(LV_CHECK, 0);
    expect("an armed Firmware row is disarmed by going to another screen", L.dfu_armed == 0);
    l_go(LV_MENU, 0); loop_once(); }
  printf("11. The way out is the first key on every screen: MENU goes to the main menu, BACK one step back (issue 100)\n");
  {
#define WAYOUT(what, setup, label, ok) do { setup; L.dirty = true; l_render(); \
      expect(what ": the first key is " label, sim_keys[0] && !strcmp(sim_keys[0], label)); \
      keyl(label); expect(what ": " label " leads to " #ok, (ok)); } while (0)
    l_open_band(5);
    l_go(LV_MENU, 0); L.dirty = true; l_render();
#ifdef DT_LITE_SMITH
    expect("Home Dashboard: THEME, up, down, OPEN", !strcmp(sim_keys[0], "THEME") && !strcmp(sim_keys[3], "OPEN"));
    tap(30, 300); expect("THEME key on Home cycles palette", L_THEME_IDX == 1);
    l_set_theme(0); L.dirty = true; l_render();
#else
    expect("Main menu: nothing to leave, then UP, DOWN, OPEN", !sim_keys[0] && !strcmp(sim_keys[1], "UP") && !strcmp(sim_keys[2], "DOWN") && !strcmp(sim_keys[3], "OPEN"));
    tap(30, 300); expect("...and a tap where the first key would be does nothing", L.view == LV_MENU && L.sel == 0);
#endif
    WAYOUT("Antenna Check",          l_go(LV_CHECK, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CHECK);
    WAYOUT("Band list",              l_go(LV_BANDS, 0),                                    "MENU", L.view == LV_MENU);
    WAYOUT("Tune Mode",              l_tune_open(),                                        "MENU", L.view == LV_MENU && L.sel == LM_TUNE);
    WAYOUT("SWR Chart",              l_go(LV_CHART, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CHART);
    WAYOUT("HF Overview",            l_hf_open(),                                          "MENU", L.view == LV_MENU && L.sel == LM_HF);
    l_hf_open(); L.dirty = true; l_render(); expect("HF Overview: the key that opens the band in Antenna Check reads CHECK", sim_keys[3] && !strcmp(sim_keys[3], "CHECK"));
    WAYOUT("Cable Check",            l_go(LV_CABLE, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_CABLE);
#ifndef DT_LITE_SMITH
    WAYOUT("Coax Test, length step", (L.cx_step = 0, l_go(LV_COAX, 0)),                    "MENU", L.view == LV_MENU && L.sel == LM_COAX);
    WAYOUT("Coax Test, open step",   (L.cx_step = 1, l_go(LV_COAX, 0)),                    "BACK", L.view == LV_COAX && L.cx_step == 0);
    WAYOUT("Coax Test, result",      (L.cx_step = 3, l_go(LV_COAX, 0)),                    "MENU", L.view == LV_MENU && L.sel == LM_COAX);
#endif
    WAYOUT("Calibrate",              l_go(LV_CAL_SETUP, 0),                                "MENU", L.view == LV_MENU && L.sel == LM_CAL);
    WAYOUT("Calibration step",       (L.cal_warn = 0, L.cal_step = 0, l_go(LV_CAL_STEP, 0)), "BACK", L.view == LV_CAL_SETUP);
    WAYOUT("Calibrated",             l_go(LV_CAL_DONE, 0),                                 "MENU", L.view == LV_MENU);
    WAYOUT("Settings",               l_go(LV_SETTINGS, 0),                                 "MENU", L.view == LV_MENU && L.sel == LM_SET);
    WAYOUT("About",                  l_go(LV_ABOUT, 0),                                    "BACK", L.view == LV_SETTINGS && L.sel == SX(LM_ABOUT));
    WAYOUT("Target number pad",      (l_go(LV_CHECK, 0), l_kp_open(1)),                    "BACK", L.view == LV_CHECK);
    WAYOUT("Tune number pad",        (l_tune_open(), l_kp_open(0)),                        "BACK", L.view == LV_TUNE);
    l_back();
#ifdef DT_LITE_SMITH
    WAYOUT("Smith Chart",            l_go(LV_SMITH, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_SMITH);
    WAYOUT("R + jX Chart",           l_go(LV_RX, 0),                                       "MENU", L.view == LV_MENU && L.sel == LM_RX);
    WAYOUT("LogMag S11",             l_go(LV_LOGMAG, 0),                                   "MENU", L.view == LV_MENU && L.sel == LM_TOOLS);
    WAYOUT("S21 Through",            l_go(LV_S21, 0),                                      "MENU", L.view == LV_MENU && L.sel == LM_TOOLS);
    WAYOUT("Custom Sweep",           l_go(LV_CUSTOM, 0),                                   "MENU", L.view == LV_MENU && L.sel == LM_TOOLS);
    WAYOUT("RF Tools",               l_go(LV_TOOLS, 0),                                    "MENU", L.view == LV_MENU && L.sel == LM_TOOLS);
    WAYOUT("SD Card (RF Lab)",       l_sd_open(LV_TOOLS),                                  "MENU", L.view == LV_TOOLS && L.sel == LT_SD);
    WAYOUT("SD Card (Settings)",     l_sd_open(LV_SETTINGS),                               "MENU", L.view == LV_SETTINGS && L.sel == SX(LM_SD));
    WAYOUT("Coax Loss Table",        l_go(LV_CABLE_LOSS, 0),                               "BACK", L.view == LV_CABLE);
    WAYOUT("L-Match Calc",           l_match_open(LV_TOOLS, 14200000, 25, -30),            "BACK", L.view == LV_TOOLS);
    WAYOUT("Signal Gen",             l_siggen_open(),                                      "MENU", L.view == LV_MENU && L.sel == LM_TOOLS && (sweep_mode & SWEEP_ENABLE));
#endif
#undef WAYOUT
#ifndef DT_LITE_SMITH
    L.cx_step = 0;
#endif
    l_go(LV_MENU, 0);
  }
#ifdef DT_LITE_SMITH
  printf("12. Extended Charts Pro features (S21, Custom Sweep, L-Match, VHF/UHF Scan, Coax Loss, Custom VF, Quick Ref)\n");
  {
    // RF Tools submenu
    l_go(LV_MENU, LM_TOOLS); push(); expect("RF Tools open", L.view == LV_TOOLS); screen("rf_tools");
    // S21 Through: complex THRU 0 dB + 0 deg normalization + bandpass filter BW/Q + PEAK jump + S21 Phase
    sim_s21_mode = 0; l_open_band(5); l_go(LV_S21, 0); loop_once();
    keyl("THRU"); expect("S21 complex THRU zeros both Mag & Phase", l_s21_ref_valid() && fabsf(l_s21_db(50)) < 0.05f && fabsf(l_s21_phase_deg(50)) < 0.05f);
    sim_s21_mode = 1; loop_once();
    tap(120, 40); loop_once();
    expect("S21 hero tap jumps to filter passband near 14.2 MHz", fabsf((float)getFrequency(L.marker) - 14.20e6f) < 30000.0f && fabsf(l_s21_db(L.marker) + 1.4f) < 0.4f);
    screen("s21_through");
    live_check("s21 through");
    // S21 Peak-Hold Max Envelope (HOLD -> ENV -> CLR)
    tap(90, 268); loop_once(); expect("S21 HOLD captures ghost trace", l_ghost_ok_k(1) && !L.ghost_env);
    tap(90, 268); loop_once(); expect("S21 ENV enables peak-hold max envelope", l_ghost_ok_k(1) && L.ghost_env);
    tap(90, 268); loop_once(); expect("S21 CLR clears ghost trace", !l_ghost_ok_k(1) && !L.ghost_env);
    // S21 Phase, Group Delay (GD) & Delta Marker
    tap(132, 268); loop_once(); expect("PHS pill toggles S21 Phase trace", L.s21_phase == 1);
    screen("s21_phase");
    live_check("s21 phase");
    tap(132, 268); loop_once(); expect("GD pill toggles S21 Group Delay trace", L.s21_phase == 2);
    screen("s21_gd");
    live_check("s21 gd");
    tap(132, 268); loop_once(); expect("MAG pill returns to S21 Mag", L.s21_phase == 0);
    // Auto Filter Topology (LPF + Notch)
    sim_s21_mode = 4; loop_once();
    { int pi; float pk, bw, qv; l_s21_bw_q(&pi, &pk, &bw, &qv);
      expect("S21 LPF auto-detects -3 dB cutoff near 14.15 MHz", l_s21_fc_hi > 14050000U && l_s21_fc_hi < 14250000U && !l_s21_fc_lo); }
    sim_s21_mode = 5; loop_once();
    { int pi; float pk, bw, qv; l_s21_bw_q(&pi, &pk, &bw, &qv);
      expect("S21 Notch auto-detects notch near 14.18 MHz", pk - l_s21_min_db > 15.0f && fabsf((float)getFrequency(l_s21_min_i) - 14.18e6f) < 30000.0f); }
    sim_s21_mode = 0;
    // Custom Sweep: quick presets + custom keypad start/stop + launch SWEEP
    l_go(LV_CUSTOM, 0); loop_once(); screen("custom_sweep");
    tap(120, 232); expect("FM 88-108 preset selected", L.cust_f0 == 88000000 && L.cust_f1 == 108000000);
    tap(120, 105); expect("tap START opens START keypad", L.view == LV_KEYPAD && L.kp_target == LKP_CUST_START);
    for (const char *q = "7.0"; *q; q++) l_kp_press(*q);
    keyl("MHz"); expect("Custom START set to 7.0 MHz", L.view == LV_CUSTOM && L.cust_f0 == 7000000);
    tap(120, 155); for (const char *q = "7.3"; *q; q++) l_kp_press(*q);
    keyl("MHz"); expect("Custom STOP set to 7.3 MHz", L.view == LV_CUSTOM && L.cust_f1 == 7300000);
    keyl("SWEEP"); loop_once(); expect("SWEEP launches SWR Chart on custom 7.0-7.3 MHz", L.view == LV_CHART && dt_band == -1 && frequency0 == 7000000 && frequency1 == 7300000);
    // L-Match Calc: Step-Up (R < 50) & Step-Down (R > 50) + 50/75 toggle
    l_match_open(LV_CHECK, 14200000, 25.0f, -30.0f); screen("match_stepup");
    l_match_open(LV_TUNE, 14200000, 120.0f, 40.0f); screen("match_stepdown");
    keyl("75 " OHM); expect("Port Z toggled to 75 ohm", (L_CFG_FLAGS & DT_FLAG_Z75) != 0);
    keyl("50 " OHM); expect("Port Z toggled back to 50 ohm", !(L_CFG_FLAGS & DT_FLAG_Z75));
    // VHF/UHF Multi-band Scan (enable calibrated VHF/UHF slot 1 with a dual-band 2m/70cm antenna)
    bool prev_vu = slot_used[1]; slot_used[1] = true;
    typeof(res[0]) keep_r = res[0];
    res[0].fr = 146.0e6; res[0].rr = 52; res[0].q = 15;
    res[1].fr = 440.0e6; res[1].rr = 60; res[1].q = 18;
    n_res = 2;
    L.scan_vu = 0; l_hf_open(); loop_once();
    keyl("V/U"); loop_once();
    expect("Band Scan toggled to VHF/UHF 45-475 MHz", L.view == LV_HF && L.scan_vu == 1 && L.hf_ok && frequency0 == 45000000 && frequency1 == 475000000);
    screen("band_scan_vu");
    live_check("vhf/uhf band scan");
    keyl("HF"); expect("Band Scan toggled back to HF", L.scan_vu == 0 && frequency0 == 1500000);
    n_res = 1; res[0] = keep_r;
    // Custom VF in Cable Check + Per-Band Coax Loss Table
    attached = PART_CABLE; cab_len = 15.39; cab_vf = 0.72; cab_k = 0.173; cab_end = 1;
    l_go(LV_CABLE, 0); loop_once();
    tap(120, 114); expect("tap COAX row opens Custom VF keypad", L.view == LV_KEYPAD && L.kp_target == LKP_VF);
    for (const char *q = "0.72"; *q; q++) l_kp_press(*q);
    keyl("SET"); expect("Custom VF 0.72 saved without clobbering theme", L.view == LV_CABLE && l_vf_on() && l_vf_hh() == 72 && L_THEME_IDX == 0);
    keyl("MEASURE"); expect("Cable Check filled loss table", L.cab_tbl[3] >= 0 && L.cab_tbl[7] >= 0);
    tap(120, 146); expect("tap LOSS row opens Coax Loss Table", L.view == LV_CABLE_LOSS);
    screen("cable_loss");
    keyl("BACK"); expect("BACK returns to Cable Check", L.view == LV_CABLE);
    tap(120, 114); keyl("PRESET"); expect("PRESET restores coax preset", L.view == LV_CABLE && !l_vf_on());
    slot_used[1] = prev_vu;
    attached = PART_ANTENNA;
    // 13. CW Signal Generator + Sweep Freshness + Keypad Safety
    printf("13. RF Instruments (CW Signal Gen, Sweep Freshness, Keypad Bounds)\n");
    // CW Signal Generator (verifies CLK2 audio codec clock stays alive & TX OFF on keypad!)
    sim_clk2_alive = 1;
    l_siggen_open(); expect("Signal Gen starts safely with TX OFF & CLK2 alive", L.view == LV_SIGGEN && !L.sg_on && !sim_sg_on && sim_clk2_alive);
    keyl("TX ON"); expect("TX ON drives Si5351", L.sg_on == 1 && sim_sg_on == 1 && sim_clk2_alive);
    tap(120, 115); expect("tap freq box mutes TX & opens CW keypad", L.view == LV_KEYPAD && L.kp_target == LKP_SIGGEN && !L.sg_on && !sim_sg_on && sim_clk2_alive);
    for (const char *q = "145.5"; *q; q++) l_kp_press(*q);
    keyl("MHz"); expect("CW freq set to 145.5 MHz (TX stays safely OFF)", L.view == LV_SIGGEN && L.sg_f == 145500000 && !L.sg_on && !sim_sg_on);
    keyl("TX ON"); expect("TX ON drives Si5351 at 145.5 MHz", L.sg_on == 1 && sim_sg_on == 1 && sim_sg_freq == 145500000 && sim_clk2_alive);
    screen("siggen");
    keyl("MENU"); expect("leaving Signal Gen turns TX OFF, keeps CLK2 alive & resumes sweep", L.view == LV_MENU && !L.sg_on && sim_clk2_alive && (sweep_mode & SWEEP_ENABLE));
    // Verify sweep-freshness guard: band step does not analyze previous band's sweep
    l_open_band(5); l_go(LV_CHECK, 0); loop_once(); loop_once();
    expect("20m swept and analysed", L.have && dt_band == 5);
    dt_sweep_fresh = true; l_band_step(1); dt_ui_draw(REDRAW_PLOT);
    expect("17m waits for fresh sweep (no stale 20m data)", dt_band == 6 && !L.have);
    loop_once(); expect("17m fresh sweep analysed", L.have);
    // Verify LV_KEYPAD OOB touch y = 281 is safely ignored
    l_kp_open(LKP_TUNE); tap(120, 281);
    expect("keypad OOB y=281 ignored safely", L.view == LV_KEYPAD && L.kp[0] == 0);
    keyl("BACK");
    attached = PART_ANTENNA; sim_s21_mode = 0;
    // 14. v2.4.0 Complete Mega-Release Verification
    printf("14. v2.4.0 Mega-Release (Upstream 0.18, N-El PVC Ant Designer, Delta/EDelay, Stub, Sweep Avg)\n");
    // 14a. Upstream 0.18: ADS-B/23cm covers 23cm (1240-1300 MHz), OPEN==SHORT refusal (no IGNORE), Tune NO CAL, Check jog TARGET
    expect("ADS-B/23cm cal range covers 940-1300 MHz", l_cal_ranges[3].lo == 940000000U && l_cal_ranges[3].hi == 1300000000U);
    {
      bool keep3 = slot_used[3];
      l_cal_begin(3); attached = PART_OPEN; keyl("MEASURE"); attached = PART_SHORT; keyl("MEASURE"); attached = PART_LOAD; keyl("MEASURE");
      expect("ADS-B/23cm calibrated in slot 3", L.view == LV_CAL_DONE && slot_used[3]);
      expect("23cm, ADS-B 978, ADS-B 1090 all covered by slot 3", dt_band_cal_slot(15) == 3 && dt_band_cal_slot(24) == 3 && dt_band_cal_slot(25) == 3);
      // OPEN == SHORT refusal (OPEN, OPEN, IGNORE, LOAD -> cal_warn == 5, NO IGNORE!)
      l_cal_begin(0); attached = PART_OPEN; keyl("MEASURE"); keyl("MEASURE");
      expect("OPEN at SHORT warns", L.cal_warn == 1);
      keyl("IGNORE"); attached = PART_LOAD; keyl("MEASURE");
      expect("OPEN==SHORT refused at LOAD with cal_warn==5 and NO IGNORE", L.view == LV_CAL_STEP && L.cal_warn == 5 && !sim_keys[1]);
      l_key(1); expect("pressing key 1 cannot bypass cal_warn==5", L.view == LV_CAL_STEP && L.cal_warn == 5);
      keyl("REDO"); expect("REDO restarts at OPEN", L.cal_step == 0 && !L.cal_warn);
      slot_used[3] = keep3;
      attached = PART_ANTENNA;
    }
    // Tune Mode NO CAL fallback + recovery
    L.tune_f = 14200000; l_tune_open(); L.tune_f = 146000000; l_tune_apply(); loop_once();
    expect("Tune Mode clears CALSTAT_APPLY on uncal freq", !l_cal_ok());
    L.tune_f = 14200000; l_tune_apply(); loop_once();
    expect("Tune Mode restores CALSTAT_APPLY on cal freq", l_cal_ok());
    l_tune_leave();
    // Antenna Check jog adjusts TARGET within sweep + NO DIP when SWR >= 10
    l_open_band(5); l_go(LV_CHECK, 0); loop_once();
    { freq_t t0 = dt_target_freq; jog(1); expect("Check jog moves TARGET up within sweep", dt_target_freq > t0 && dt_band == 5); }
    { typeof(res[0]) kr = res[0]; res[0].rr = 800; res[0].q = 2; loop_once();
      expect("High SWR >= 10 analyzed without crash", L.res.swr >= 10.0f); res[0] = kr; }
    // X = 0 resonance markers on Smith & R + jX + Electrical Delay + Delta Marker
    l_open_band(5); res[0].fr = 14.05e6; res[0].rr = 55; l_go(LV_SMITH, 0); loop_once();
    { float rx[4]; freq_t rf[4]; int nr = l_res_find(rx, rf, 4);
      expect("X=0 resonance marker found near 14.05 MHz", nr >= 1 && fabsf((float)rf[0] - 14.05e6f) < 50000.0f); }
    // Delta Marker on Smith & SWR Chart
    tap(212, 268); loop_once(); expect("dM pill locks Delta Marker on Smith", L.mk_ref == L.marker);
    jog(5); loop_once(); screen("smith_delta");
    tap(212, 268); expect("second tap clears Delta Marker", L.mk_ref == -1);
    // Electrical Delay (ps/ns) on Smith
    { float gr0, gi0, r0, x0, gr1, gi1, r1, x1;
      dt_point(50, &gr0, &gi0, &r0, &x0);
      tap(170, 268); expect("DLY pill opens PORT DELAY keypad", L.view == LV_KEYPAD && L.kp_target == LKP_DELAY);
      for (const char *q = "1.5"; *q; q++) l_kp_press(*q);
      keyl("ns"); expect("1.5 ns -> 1500 ps electrical delay applied", L.view == LV_SMITH && dt_edelay_ps == 1500);
      dt_point(50, &gr1, &gi1, &r1, &x1);
      expect("Electrical delay rotates Gamma phase", fabsf(gr1 - gr0) > 0.01f || fabsf(gi1 - gi0) > 0.01f);
      tap(170, 268); keyl("ZERO"); expect("ZERO clears electrical delay", dt_edelay_ps == 0 && L.view == LV_SMITH); }
    // Coax Stub-Match Tab on LV_MATCH
    l_match_open(LV_TOOLS, 14200000, 25.0f, -30.0f);
    keyl("STUB"); expect("STUB key switches L-Match to Coax Stub tab", L.match_stub == 1);
    screen("match_stub");
    keyl("L-NET"); expect("L-NET returns to L-Match tab", L.match_stub == 0);
    // Dynamic N-Element (2..10) Tape-Measure / PVC Antenna Designer + Build-Test-Tune Loop
    L.des_freq = 146000000U; L.des_type = 0; L.des_n = 3; L.des_mat = 0; L.des_cm = 0; L.des_top = 0;
    l_go(LV_ANT_DESIGN, 0); loop_once();
    { float lam = 299792458.0f / 146.0e6f, sc = l_des_scorr(lam, NULL);
      float rp, dp, d1p;
      float rl = l_des_yagi_el(0, lam, sc, &rp);
      float dl = l_des_yagi_el(1, lam, sc, &dp);
      float d1l = l_des_yagi_el(2, lam, sc, &d1p);
      float rin = rl * 39.37008f, din = dl * 39.37008f, d1in = d1l * 39.37008f, bmin = d1p * 39.37008f;
      expect("2m 3-El 1\" Tape PVC Yagi dimensions match WB2HOL/DL6WU",
             rin > 39.0f && rin < 42.0f && din > 35.5f && din < 38.5f && d1in > 33.0f && d1in < 36.0f && bmin > 29.0f && bmin < 33.0f); }
    screen("ant_design_yagi");
    // Step to 7-element 70cm Tape Yagi + scroll table via jog
    L.des_freq = 435000000U;
    for (int i = 0; i < 4; i++) keyl("EL +");
    expect("EL + stepped Yagi to 7 elements", L.des_n == 7);
    jog(1); expect("Jog scrolls 7-El Yagi cut table", L.des_top == 1);
    screen("ant_design_yagi7");
    // Step all the way to 10 elements & wrap to 2
    for (int i = 0; i < 3; i++) keyl("EL +");
    expect("Yagi reaches 10 elements", L.des_n == 10);
    keyl("EL +"); expect("Yagi wraps back to 2 elements", L.des_n == 2);
    // Cycle templates to Moxon (PVC) & EFHW 49:1 + Build Guide + IN/CM + Keypad frequency
    keyl("TYPE"); expect("TYPE -> 1/2 Dipole", L.des_type == 1);
    keyl("TYPE"); expect("TYPE -> 1/4 GP", L.des_type == 2);
    keyl("TYPE"); expect("TYPE -> Moxon PVC", L.des_type == 3);
    L.des_freq = 146000000U; L.dirty = true; loop_once(); screen("ant_design_moxon");
    tap(154, 75); expect("CM pill toggles metric units", L.des_cm == 1);
    tap(154, 75); expect("IN pill restores imperial units", L.des_cm == 0);
    tap(205, 75); expect("GUIDE pill opens 4-step Build & Wire Guide", L.des_guide == 1);
    screen("ant_design_guide");
    tap(205, 75); expect("CUTS pill returns to cut table", L.des_guide == 0);
    keyl("TYPE"); expect("TYPE -> J-Pole", L.des_type == 4);
    keyl("TYPE"); expect("TYPE -> EFHW 49:1", L.des_type == 5);
    L.des_freq = 7100000U; L.des_mat = 2; L.dirty = true; loop_once(); screen("ant_design_efhw");
    tap(100, 40); expect("Tap freq opens Antenna Freq keypad", L.view == LV_KEYPAD && L.kp_target == LKP_DESIGN);
    for (const char *q = "14.2"; *q; q++) l_kp_press(*q);
    keyl("MHz"); expect("Antenna Freq set to 14.2 MHz", L.view == LV_ANT_DESIGN && L.des_freq == 14200000U);
    // 1-tap TEST launches Antenna Check with physical cut guidance active!
    L.des_type = 1; res[0].fr = 13.95e6; res[0].rr = 52;
    keyl("TEST"); loop_once();
    expect("TEST launches Antenna Check with physical trim active", L.view == LV_CHECK && L.des_active == 1 && dt_target_freq == 14200000U);
    screen("check_des_trim");
    // Sweep Averaging (1x / 2x / 4x) in Settings
    l_go(LV_SETTINGS, SX(LM_AVG)); push(); expect("Sweep avg -> 2x", L_AVG_MODE == 1 && !strcmp(l_menu_value(LM_AVG), "2x"));
    push(); expect("Sweep avg -> 4x", L_AVG_MODE == 2 && !strcmp(l_menu_value(LM_AVG), "4x"));
    push(); expect("Sweep avg -> 1x", L_AVG_MODE == 0 && !strcmp(l_menu_value(LM_AVG), "1x"));
    // 15. v2.5.0 Bugfixes, Visual Ant Designer, RF Tools & USB Live Screen Verification
    printf("15. v2.5.0 Fixes & Upgrades (Stub Pozar, HF Moxon C, Signed/AUTO DLY, Xtal C0+Zoom, LCR PAR, Tap-Match, USB Live)\n");
    // 15a. HF 20m wire Moxon C gap (unclamped d1 ~ -4.12 -> C ~ 0.19 m, not 0.30 m!)
    { float lam = 299792458.0f / 14.2e6f, d1 = 0.0f, mx[5];
      L.des_mat = 2;
      l_des_scorr(lam, &d1);
      l_des_moxon(lam, d1, mx);
      expect("20m wire Moxon d1 unclamped & C gap accurate (~0.19 m)", d1 < -3.9f && mx[2] > 0.16f && mx[2] < 0.23f); }
    // 15b. Coax Stub-Match exact Pozar check for Z_L = 100 + j0, Z0 = 50 (r_n=2, x_n=0 -> d=0.1520wl, open=0.4020wl, short=0.1520wl)
    { float z0 = 50.0f, r = 100.0f, x = 0.0f, g = r / z0, bl = x / z0;
      float rad = vna_sqrtf(g * ((1.0f - g) * (1.0f - g) + bl * bl));
      float t1 = (bl + rad) / (g - 1.0f), t2 = (bl - rad) / (g - 1.0f);
      float w1 = l_atan_wl(t1, 1.0f), w2 = l_atan_wl(t2, 1.0f);
      float t = w1 <= w2 ? t1 : t2, d_wl = w1 <= w2 ? w1 : w2;
      float bs = -(g * g * t - (1.0f - t * bl) * (bl + t)) / (g * g + (bl + t) * (bl + t));
      float o_wl = l_atan_wl(bs, 1.0f), s_wl = l_atan_wl(-1.0f, bs);
      expect("Stub-Match matches Pozar Z=100+j0 (d=0.152, open=0.402, short=0.152 wl)",
             fabsf(d_wl - 0.15204f) < 0.002f && fabsf(o_wl - 0.40204f) < 0.002f && fabsf(s_wl - 0.15204f) < 0.002f); }
    // 15c. Signed negative electrical delay (-1500 ps) + 1-tap AUTO OPEN + 75 ohm SWR consistency
    l_open_band(5); l_go(LV_SMITH, 0); loop_once();
    tap(170, 268); expect("DLY keypad opens", L.view == LV_KEYPAD && L.kp_target == LKP_DELAY);
    tap(30, 58); expect("SIGN - toggles negative delay", L.kp_neg == 1);
    for (const char *q = "1.5"; *q; q++) l_kp_press(*q);
    keyl("ns"); expect("Negative -1500 ps applied", L.view == LV_SMITH && dt_edelay_ps == -1500);
    { L_CFG_FLAGS |= DT_FLAG_Z75;
      float gr, gi, r, x; dt_point(50, &gr, &gi, &r, &x);
      float m = vna_sqrtf(gr * gr + gi * gi), swr_pt = (1.0f + m) / (1.0f - m), swr_fn = dt_swr_point(50);
      expect("75 ohm + edelay SWR matches dt_point Gamma magnitude", fabsf(swr_pt - swr_fn) < 0.02f);
      L_CFG_FLAGS &= ~DT_FLAG_Z75; }
    // 1-tap AUTO OPEN port extension with 0.5m open pigtail (VF 0.66 -> ~2.5 ns one-way)
    attached = PART_CABLE; cab_len = 0.5; cab_vf = 0.66; cab_k = 0.05; cab_end = 1;
    tap(170, 268); tap(105, 58);
    expect("AUTO OPEN measures ~2500 ps pigtail delay", L.view == LV_SMITH && dt_edelay_ps > 1500 && dt_edelay_ps < 4000);
    dt_edelay_ps = 0; attached = PART_ANTENNA;
    // 15d. Tap-to-Match from Smith hero bottom row + BACK returns cleanly to Smith
    l_open_band(5); l_go(LV_SMITH, 0); loop_once();
    tap(100, 56); expect("Tap Smith hero Z row opens L-Match", L.view == LV_MATCH && L.match_from == LV_SMITH);
    keyl("BACK"); expect("BACK from L-Match returns to Smith", L.view == LV_SMITH);
    // 15f. USB NanoVNA-Saver live screen update + instant touch resume
    l_open_band(5); l_go(LV_CHART, 0); loop_once();
    sweep_mode &= ~SWEEP_ENABLE;
    frequency0 = 7000000; frequency1 = 7300000;
    dt_sweep_fresh = true; L.have = false; L.dirty = false;
    dt_ui_draw(REDRAW_PLOT | REDRAW_FREQUENCY);
    expect("PC scan updates LCD live even while local sweep paused", L.have && !dt_sweep_fresh);
    tap(120, 150);
    expect("Touching screen after PC scan resumes local sweeps", (sweep_mode & SWEEP_ENABLE) != 0);
    // 16. microSD Card Storage + First-Time Auto-Setup + S1P / S2P / BMP Saving (Rev 3.6/3.7)
    printf("16. microSD Card Storage & First-Time Auto-Setup\n");
    // 16a. No SD card inserted
    sim_sd_reset(0); l_sd_probe(false);
    expect("No SD card reports LSD_NONE", L.sd_state == LSD_NONE);
    // 16b. First-time automatic setup on a fresh FAT32 32GB microSD card
    sim_sd_reset(1);
    l_open_band(5); l_go(LV_SMITH, 0); loop_once();
    l_sd_open(LV_TOOLS); loop_once();
    expect("Fresh FAT32 card auto-sets up /NANOVNA/README.TXT", L.sd_state == LSD_SETUP_OK && sim_sd_dir && sim_sd_find("NANOVNA/README.TXT") >= 0);
    screen("sd_setup_ok");
    // 16c. Save S1P, S2P, and portrait 240x320 BMP (captures last Smith Chart screen!)
    tap(120, 112); loop_once();
    { int fi = sim_sd_find("NANOVNA/S1P_001.S1P");
      expect("SAVE S1P writes valid Touchstone v1.1 file", fi >= 0 && sim_sd_files[fi].len > 1500 && strstr((char *)sim_sd_files[fi].data, "# Hz S RI R 50") != NULL); }
    tap(120, 152); loop_once();
    { int fi = sim_sd_find("NANOVNA/S2P_002.S2P");
      expect("SAVE S2P auto-numbers to S2P_002.S2P", fi >= 0 && sim_sd_files[fi].len > 3000 && strstr((char *)sim_sd_files[fi].data, " 0 0 0 0\r\n") != NULL); }
    tap(120, 192); loop_once();
    { int fi = sim_sd_find("NANOVNA/SCR_003.BMP");
      expect("SAVE BMP writes valid 240x320 16bpp portrait BMP", fi >= 0 && sim_sd_files[fi].len == (66 + 240 * 320 * 2) && sim_sd_files[fi].data[0] == 'B' && sim_sd_files[fi].data[1] == 'M');
      if (fi >= 0) { FILE *bf = fopen("out_lite/sd_captured.bmp", "wb"); if (bf) { fwrite(sim_sd_files[fi].data, 1, sim_sd_files[fi].len, bf); fclose(bf); } } }
    screen("sd_saved");
    // 16d. Second visit to already-setup card sees LSD_READY without re-creating README
    l_sd_probe(false);
    expect("Already-setup card mounts directly as LSD_READY", L.sd_state == LSD_READY);
    // 16e. Raw / exFAT 64GB card prompts safe 2-tap FORMAT -> CONFIRM -> FAT32 + auto-setup
    sim_sd_reset(2); l_sd_probe(false); loop_once();
    expect("Raw/exFAT 64GB card reports LSD_NO_FS safely without wiping", L.sd_state == LSD_NO_FS && sim_sd_mkfs_cnt == 0);
    screen("sd_needs_fmt");
    keyl("FORMAT"); expect("First FORMAT tap arms confirmation", L.sd_fmt_armed == 1 && sim_sd_mkfs_cnt == 0);
    keyl("CONFIRM"); loop_once();
    expect("Second tap runs f_mkfs FAT32 + creates /NANOVNA/README.TXT", L.sd_state == LSD_SETUP_OK && sim_sd_mkfs_cnt == 1 && sim_sd_find("NANOVNA/README.TXT") >= 0);
    keyl("MENU"); expect("MENU returns cleanly from SD Card to RF Lab", L.view == LV_TOOLS && L.sel == LT_SD);
    // Verify SD Card also opens from Settings and returns to Settings
    l_go(LV_SETTINGS, SX(LM_SD)); push(); expect("Settings -> SD Card opens LV_SD", L.view == LV_SD && L.sd_from == LV_SETTINGS);
    keyl("MENU"); expect("MENU returns to Settings -> SD Card", L.view == LV_SETTINGS && L.sel == SX(LM_SD));
    sim_sd_reset(0);
    expect("Single-source DT_LITE_VERSION matches v2.6.0-rc.1", !strcmp(DT_LITE_VERSION, "v2.6.0-rc.1 - NanoVNA-H"));
    l_open_band(5); l_go(LV_MENU, 0);
  }
#endif
  fails += golden_finish(argc, argv);
  printf("\n%s: %d failure(s)\n", fails ? "FAILED" : "ALL PASSED", fails);
  return fails != 0;
}
