# NanoVNA-NS v2.4 (NanoVNA-H 2.8")

An independent **2.8" NanoVNA-H (`STM32F072`)** firmware by **[NorthernStudios (@uzzambutt)](https://github.com/uzzambutt)**, forked from [NanoVNA-DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick) by HamRadioDude, built on [NanoVNA-D](https://github.com/DiSlord/NanoVNA-D) by DiSlord and the original [NanoVNA](https://github.com/ttrftech/NanoVNA) by edy555.

Turn your 2.8" NanoVNA-H into a handheld portrait RF lab—hold it with the ports on top and run **Antenna Check** (with physical cut/trim guidance), **Dynamic `N`-Element (`2–10`) Tape-Measure & PVC Antenna Designer**, **Tune Mode**, **SWR** (with `1–2` fine zoom, ghost/min-envelope & Delta Marker), **Smith Chart** (`50 Ω` & `75 Ω`, `X = 0` resonance markers, Electrical Delay `ps`/`ns`, Delta Marker & `|Γ|` vector), **R + jX** (with `X = 0` callout), **LogMag S11**, **PORT 2 S21 Through** (complex magnitude + `0°` phase THRU, auto `BP`/`LPF`/`HPF`/`NOTCH` detection & peak-hold envelope), **Common-Mode Choke Check**, **Custom Sweep**, **L-Match & Coax Stub-Match Calculator**, **CW RF Signal Generator**, **LCR / SRF Meter**, **TDR Visual Cable Fault Graph** (with Open `+G` / Short `-G` polarity & multi-peak jump), **Quartz Crystal BVD Analyzer** (`Fs`, `Fp`, `Rm`, `Qu`, `Lm`, `Cm`), **Cable Check + 12-band Coax Loss**, and **Coax Test (`Z0` / `VF`)**.

> **Hardware target:** **2.8" NanoVNA-H (`STM32F072`, 128 KB flash)** only. Never flash this `.bin` onto a NanoVNA-H4, F V2, or V2_2.
> **Bug reports & feature requests:** please open an issue on **[uzzambutt/NanoVNA-DipStickV2/issues](https://github.com/uzzambutt/NanoVNA-DipStickV2/issues)** (not on upstream `HamRadioDude/NanoVNA-DipStick`).

| Main Menu (`PAPER`) | Dynamic Yagi Designer (`2–10` El) | Choke Check (`|Zcm|`) | About (`NanoVNA-NS v2.4`) |
|---|---|---|---|
| ![Main Menu](doc/dt-lite/menu.png) | ![Ant Designer](doc/dt-lite/ant-designer.png) | ![Choke Check](doc/dt-lite/choke-check.png) | ![About](doc/dt-lite/about.png) |

---

## Features (`TARGET=F072 SMITH=1`)

### UI, Branding, Themes & Navigation
- **Redesigned Industrial Portrait UI (240×320, ports on top):** Hardware-first launcher with custom two-tone pixel icons, crisp 1-bit Flipper-style typography, inverted solid-shadow focus pills, dotted scrollbar, tactile keycaps, pixel battery meter, folded-ribbon **`N`** logo adapted to every theme, and a **NanoVNA-NS** About page with scannable GitHub profile (`@uzzambutt`) and repo (`NanoVNA-DipStickV2`) QR codes.
- **5 Hardware Themes (`THEME` key on Home or `Settings → Theme`):** **PAPER** (warm off-white + orange accent, default), **FLIPPER** (high-visibility hardware orange + black), **CARBON** (dark matte charcoal + orange), **MONO** (high-contrast monochrome), and **GREEN** (phosphor green).
- **Grouped 4-Tab Band Picker (`Bands`):** Segmented tabs for **HF**, **V/U**, **LoRa**, and **SVC** (`Airband`, `MURS`, `Marine`, `GMRS/FRS`, `CB`, `ADS-B 978/1090`), showing calibration coverage for every band.
- **On-Screen Numeric Keypad:** Type exact target frequencies (MHz/kHz), Antenna Designer frequencies, Electrical Delay (`ps`/`ns` with coax `mm` hint), CW Signal Generator frequencies, custom sweep start/stop limits, or custom coax velocity factor (`0.30–0.99`).
- **Power-User Settings:** **`50 Ω / 75 Ω` Port Reference** (with persistent `75 Ω` badge on all S11 screens), coherent **`1x / 2x / 4x` Sweep Averaging** (`Settings → Sweep avg`), and **Quick Reference Card** (`SWR ↔ RL ↔ FWD% ↔ REFL%` + Dipole/¼λ Cut Helper).

### Dynamic `N`-Element Tape-Measure & PVC Antenna Designer + Build-Test-Tune Loop (`RF Lab → Ant Designer`)
- **5 Templates:** **Yagi (PVC)** with user-defined **`2..10` elements** (`EL +` key/pill) using DL6WU / NBS progressive lengths and boom spacings, **½λ Dipole**, **¼λ Ground Plane**, **Moxon Rectangle (PVC)** (exact Cebik polynomials `A/B/C/D/E`), and **J-Pole**.
- **Real-World Materials:** Built-in diameter-to-wavelength shortening for **`1"` Steel Measuring Tape**, **`¾"` Steel Tape**, **Wire**, and **Tube**, with zero boom-detuning correction for insulated PVC booms.
- **Cut & Drill Sheet:** Scaled top-down schematic, scrollable **Cut Length & PVC Boom Mark Table** (`INCHES` or `CM/MM` toggle), 50 Ω beta/hairpin stub length, and estimated forward gain (`dBi`).
- **1-Tap Build-Test-Tune (`TEST`):** Jumps straight into **Antenna Check** locked to your design frequency and automatically converts measured frequency offset into **physical cut/trim guidance** (e.g., `TRIM 0.35"/S`, `ADD 9mm/S`, or `RES OK: MATCH`).

### Antenna Analysis & S11 Charts (`PORT 1`)
- **Antenna Check:** Large SWR at target with 10-bar hardware meter & `FWD%`, best SWR + frequency, **`2:1 BANDWIDTH`**, **`Z (TAP=MATCH)`** jump to L-Match / Stub-Match, **SHORTEN / LENGTHEN / ON TARGET / NO DIP** hints (or physical `TRIM`/`ADD` after Designer `TEST`), jog wheel slides **`TARGET`** inside the sweep (soft keys step bands), ITU band-plan **MODE** targets, and a live mini-graph.
- **4 Live S11 Charts** (press **CHART** or click the jog wheel to cycle):
  1. **SWR Chart (`1.0–4.0` & Fine `1.0–2.0` Zoom):** Tap the Y-axis for **Fine SWR Zoom (`1.0–2.0`)**; tap **`[HOLD]` → `[ENV]` → `[CLR]`** for ghost trace / live min-dip envelope; tap **`[MIN]`** to jump to the dip; tap **`[dM]`** for **Delta Marker** (`Δf`, `ΔSWR`).
  2. **Smith Chart (`50 Ω` & `75 Ω`):** Properly re-referenced via singularity-free Möbius transform, with 2:1 SWR circle, **`X = 0` resonance markers** along the real axis, **`[DLY]` Electrical Delay / Port Extension** (`ps`/`ns`), **`[dM]` Delta Marker**, live `|Γ|` magnitude + phase `°`, impedance `R ± jX`, and equivalent series **`L` / `C`**.
  3. **R + jX Chart:** Auto-scaling symmetrically (`±25 Ω` to `±5000 Ω`) with high-contrast dual traces, **`X = 0` resonance rings & frequency callout**, **`[DLY]`**, and **`[dM]`**.
  4. **Return Loss (`S11 LogMag dB`):** `0` to `-40 dB` with dashed `-10 dB` (`~2:1 SWR`) line, **`[MIN]`**, and **`[dM]`**.
- **Tune Mode:** Continuous single-frequency sweep with `NO CAL` warning when uncalibrated, huge SWR, auto-scaling impedance (`Ω` / `kΩ`), **`Z (TAP=MATCH)`**, **`EQUIV. L / C`**, **`RETURN LOSS`**, **`FWD / REFL %`**, and SWR bar with best-seen marker.
- **Multi-Band Scan (`Band Scan`):** Toggle between **HF Overview** (`1.5–31 MHz`, 10 HF bands) and **VHF/UHF Scan** (`45–475 MHz`, 9 bands).

### RF Lab & Bench Instruments (`Main Menu → RF Lab`, 11 Tools)
- **Ant Designer (`Yagi/PVC`):** Dynamic `2–10` element Tape-Measure / PVC Yagi, Dipole, 1/4 GP, Moxon, and J-Pole designer + 1-tap `TEST` loop.
- **PORT 2 (`S21`) Through + Auto Filter + Peak-Hold + Complex Phase:** Complex **`THRU`** calibration zeros both magnitude (`0.0 dB`) and phase (`0.0°`). Automatically classifies **`BP` (`BW` + `Q`)**, **`LPF Fc`**, **`HPF Fc`**, and **`NOTCH`**, supports **`[HOLD]` → `[ENV]` (Peak-Hold Max Envelope) → `[CLR]`**, **`[PHS]`/`[MAG]`** phase (`±180°`), and **`[dM]`** Delta Marker.
- **Common-Mode Choke Check (`Choke Check`):** Measures ferrite balun / line-isolator choking across PORT 1 → PORT 2 in `dB` and complex **`|Zcm|`** (`Ω`/`kΩ`), tracks worst choking across the span, draws a `-25 dB` target line, and grades **`PASS`** (`≥ 25 dB`), **`OK`** (`≥ 15 dB`), or **`WEAK`**.
- **CW RF Signal Generator (`Signal Gen`):** PORT 1 Si5351 CW source (`50 kHz – 900 MHz+`) with keypad entry, jog step tuning, `2/4/6/8 mA` drive, harmonic readout, and safe `TX OFF` default.
- **LCR / Component & SRF Meter (`LCR / SRF`):** Measures inductors, capacitors, chokes, and resistors (`L/C`, `ESR (R)`, `X`, `Q`, `|Z|`, `Phase °`) and automatically finds series or parallel **Self-Resonant Frequency (`SRF`)** via singularity-free `Im(Γ) = 0` crossing.
- **Visual Cable Fault Graph (`TDR Fault`):** Hann-windowed inverse DFT (`1× / 2× / 4× / 8×` zoom, automatic VHF/UHF high-res on `8×`) with **Open (`+G`) vs Short (`-G`) polarity**, **`[PEAK]` multi-peak fault cycling**, and `75 Ω` support.
- **Quartz Crystal BVD Analyzer (`Xtal Analyzer`):** Sweeps a crystal on S21 (`5`-decimal sub-kHz readout on narrow spans) and computes **`Fs`**, **`Fp`**, **`IL`**, **`-3 dB BW`**, **`Rm`** (`50 Ω` fixture), unloaded **`Qu`**, and full Butterworth–Van Dyke motional **`Lm` (`mH`/`µH`)** & **`Cm` (`fF`/`pF`)**, with 1-tap **`ZOOM`** onto `Fs`.
- **Custom Frequency Span (`Custom Sweep`):** Arbitrary Start/Stop frequencies, presets (`HF 1-30`, `FM 88-108`, `VU 50-470`), and direct launch into **SWEEP**, **S21**, **CHECK**, or **XTAL**.
- **L-Match & Coax Stub-Match Calculator (`L-Match Calc`):** Low-Pass & High-Pass L-networks (`nH`/`µH`/`pF`/`nF`) PLUS 1-tap **`STUB` ↔ `L-NET`** toggle for single-stub coax matching (tap distance `d` from load + open/short stub lengths at your active coax VF).
- **Coax Test (`Z0` & `VF`):** Characteristic impedance (`Z0`), one-way delay, and actual velocity factor from open + shorted sweeps.

### Cable Check, 4-Range Calibration & PC Link
- **Cable Check:** Length (`ft`/`m`) or distance to short, open/short/loaded detection, `100 MHz` coax loss, **Custom VF (`0.30–0.99`)**, and a **12-band Coax Loss Table** (`160m`–`70cm`).
- **Guided Calibration Wizard (4 Ranges):** `HF ALL` (`1.5–31 MHz`, slot 0), `VHF/UHF` (`45–475 MHz`, slot 1), `LoRa/33cm` (`800–1000 MHz`, slot 2), and **`ADS-B/23cm` (`940–1300 MHz`, slot 3)** covering `23cm`, `ADS-B 978`, and `ADS-B 1090`, with live wrong-part checks and **`OPEN == SHORT` refusal** (`REDO` only).
- **Full USB PC Link:** Preserves all 15 USB commands required by **NanoVNA-Saver** and **NanoVNA-App** (`tools/check_lite.sh`: `0` contract problems).

---

## Complete NanoVNA-H Screen Gallery (47 Screens, 240×320)

### 1. 5 Hardware Themes (`PAPER`, `FLIPPER`, `CARBON`, `MONO`, `GREEN`)

| PAPER (Default) | FLIPPER Orange | CARBON Dark | MONO | GREEN Phosphor |
|---|---|---|---|---|
| ![PAPER](doc/dt-lite/menu.png) | ![FLIPPER](doc/dt-lite/menu-flipper.png) | ![CARBON](doc/dt-lite/menu-carbon.png) | ![MONO](doc/dt-lite/menu-mono.png) | ![GREEN](doc/dt-lite/menu-green.png) |

### 2. Dynamic `N`-Element Antenna Designer & Build-Test-Tune Loop

| 2m 3-El Tape PVC Yagi | 70cm 7-El Yagi (Scrolled) | 2m Moxon Rectangle (PVC) | 1-Tap `TEST` Physical Trim |
|---|---|---|---|
| ![3-El Yagi](doc/dt-lite/ant-designer.png) | ![7-El Yagi](doc/dt-lite/ant-designer-7el.png) | ![Moxon PVC](doc/dt-lite/ant-designer-moxon.png) | ![Physical Trim](doc/dt-lite/check-design-trim.png) |

### 3. RF Lab, Grouped Bands & Settings (`Sweep avg`)

| Main Menu | RF Lab (11 Tools) | Grouped Band Picker | Settings (`Sweep avg`) |
|---|---|---|---|
| ![Main Menu](doc/dt-lite/menu.png) | ![RF Lab](doc/dt-lite/rf-tools.png) | ![Grouped Band Picker](doc/dt-lite/bands-grouped.png) | ![Settings](doc/dt-lite/settings.png) |

### 4. Antenna Check & Numeric Keypad

| Antenna Check (`PAPER`) | On Target (`✓`) | Antenna Check (`FLIPPER`) | Frequency Keypad |
|---|---|---|---|
| ![Antenna Check](doc/dt-lite/antenna-check.png) | ![On Target](doc/dt-lite/antenna-check-on-target.png) | ![Antenna Check FLIPPER](doc/dt-lite/antenna-check-dt-dark.png) | ![Keypad](doc/dt-lite/keypad-target.png) |

### 5. S11 Charts, `X = 0` Resonance, Delta Marker & Electrical Delay

| SWR Chart (`1–4`) | SWR Fine Zoom (`1–2`) | SWR Ghost / Envelope | Smith (`X=0`, `DLY`, `dM`) |
|---|---|---|---|
| ![SWR Chart](doc/dt-lite/swr-chart.png) | ![SWR Zoom 1-2](doc/dt-lite/swr-zoom.png) | ![SWR Ghost Hold](doc/dt-lite/swr-ghost.png) | ![Smith Delta](doc/dt-lite/smith-delta.png) |

| Smith Chart (`|Γ| / L,C`) | R + jX (`X=0` Callout) | Return Loss (`LogMag S11`) |
|---|---|---|
| ![Smith Chart](doc/dt-lite/smith-chart.png) | ![R + jX Chart](doc/dt-lite/rx-chart.png) | ![LogMag S11](doc/dt-lite/logmag-chart.png) |

### 6. PORT 2 (`S21`), Common-Mode Choke Check, Custom Sweep & L-Match / Stub-Match

| S21 Through (`BW/Q` / `ENV`) | S21 Phase (`0°` THRU) | Choke Check (`|Zcm|`) | Custom Frequency Span |
|---|---|---|---|
| ![S21 Through](doc/dt-lite/s21-through.png) | ![S21 Phase](doc/dt-lite/s21-phase.png) | ![Choke Check](doc/dt-lite/choke-check.png) | ![Custom Sweep](doc/dt-lite/custom-sweep.png) |

| L-Match (Step-Up) | L-Match (Step-Down) | Coax Stub-Match (`STUB`) |
|---|---|---|
| ![L-Match Step-Up](doc/dt-lite/match-stepup.png) | ![L-Match Step-Down](doc/dt-lite/match-stepdown.png) | ![Coax Stub Match](doc/dt-lite/match-stub.png) |

### 7. Bench Instruments (Signal Gen, LCR/SRF, TDR Polarity, Xtal BVD)

| CW RF Signal Generator | LCR / SRF Component Meter | TDR Fault (`+G` / `-G`) | Xtal BVD (`Lm` / `Cm`) |
|---|---|---|---|
| ![CW Signal Gen](doc/dt-lite/siggen.png) | ![LCR / SRF Meter](doc/dt-lite/lcr-meter.png) | ![TDR Fault Graph](doc/dt-lite/tdr-fault.png) | ![Xtal Analyzer](doc/dt-lite/xtal-analyzer.png) |

### 8. Tune Mode, Band Scan, Cable Check & Coax Test

| Tune Mode | HF Band Scan (`1.5–31 MHz`) | VHF/UHF Scan (`45–475 MHz`) | Coax Test (`Z0` & `VF`) |
|---|---|---|---|
| ![Tune Mode](doc/dt-lite/tune.png) | ![HF Band Scan](doc/dt-lite/hf-scan.png) | ![VHF/UHF Band Scan](doc/dt-lite/vhf-uhf-scan.png) | ![Coax Test](doc/dt-lite/coax-test.png) |

| Cable Check (Open) | Cable Check (Short Fault) | 12-Band Coax Loss Table |
|---|---|---|
| ![Cable Check](doc/dt-lite/cable-check.png) | ![Cable Check Short](doc/dt-lite/cable-short.png) | ![Coax Loss Table](doc/dt-lite/cable-loss-table.png) |

### 9. 4-Range Calibration Wizard, Quick Ref & About (`NanoVNA-NS v2.4`)

| Calibrate (4 Ranges) | PORT 1 OPEN Step | Wrong-Part Warning | Calibrated & Saved |
|---|---|---|---|
| ![Calibrate Ranges](doc/dt-lite/calibrate-setup.png) | ![Calibrate Open](doc/dt-lite/calibrate.png) | ![Wrong Part Warning](doc/dt-lite/calibrate-wrong-part.png) | ![Calibrated](doc/dt-lite/calibrate-done.png) |

| Quick Ref + Cut Helper | About (`NanoVNA-NS v2.4` + QR Codes) |
|---|---|
| ![Quick Ref](doc/dt-lite/quick-ref.png) | ![About](doc/dt-lite/about.png) |

---

## Controls Quick Reference

| Screen | Jog Up / Down | Jog Press | Jog Long Press | Touch Shortcuts |
|---|---|---|---|---|
| **Lists** (Menu, RF Lab, Bands, Settings) | Move selection | Open / Toggle | Back / Menu | Tap row to select/open; tap 4-tab bar on **Bands** |
| **Ant Designer** | Scroll cut table / cycle type | Launch **TEST** | Menu | Tap freq (keypad); tap **Material**, **`N` EL (+)**, **`INCHES`/`CM`** pills; tap table to scroll |
| **Antenna Check** | Slide **TARGET** within sweep | Cycle MODE | Menu | Soft keys **▼/▲** step bands; tap **TARGET** (keypad); tap **Z** (L-Match); tap mini-graph (**HOLD/ENV/CLR**) |
| **Tune Mode** | Move frequency | Next step size | Menu | Tap **FREQUENCY** (keypad); tap **Z** (L-Match) |
| **SWR / Smith / R+jX / LogMag** | Move marker | Next chart | Menu | Tap plot (marker); tap hero/**`[MIN]`** (dip); **`[HOLD]`→`[ENV]`→`[CLR]`**; **`[DLY]`** (delay `ps`/`ns`); **`[dM]`** (delta) |
| **S21 Through / Phase** | Move marker | Capture **THRU** | Menu | Tap plot (marker); **`[HOLD]`→`[ENV]`→`[CLR]`** (peak-hold); **`[PHS]`/`[MAG]`**; **`[dM]`** |
| **Choke Check** | Move marker | Capture **THRU** | Menu | Tap plot (marker); tap hero (worst choking freq) |
| **L-Match / Stub-Match** | — | Back | Back | Press **`50/75 Ω`**, **`STUB`/`L-NET`**, or **`REFRESH`** |
| **Signal Gen (CW)** | Step frequency | Toggle **TX ON/OFF** | Menu (TX OFF) | Tap freq box (keypad); tap **STEP** or **DRIVE** rows |
| **LCR / SRF Meter** | Move marker | Jump to **SRF** | Menu | Tap reactance plot (marker); press **SRF** |
| **TDR Fault Graph** | Move cursor | **MEASURE** | Menu | Tap graph (cursor); tap **`[PEAK]`** (cycle fault peaks); tap **`[1x/2x/4x/8x]`** (zoom) |
| **Xtal Analyzer** | — | Capture **THRU** | Menu | Press **SPAN** (Custom Sweep), **THRU** (0 dB ref), **ZOOM** (lock onto `Fs`) |
| **Band Scan (HF / V/U)** | Move marker | Open band in Check | Menu | Tap hero (dip); press **V/U** or **HF** |
| **Cable Check** | Cycle coax preset | Measure | Menu | Tap hero (open **TDR**); tap **COAX / VF** (custom VF); tap **LOSS** (12-band table) |

---

## Installing on Your 2.8" NanoVNA-H

> **Important:** Only flash **`NanoVNA-NS.bin`** (`build/H.bin`) onto a **2.8" NanoVNA-H (`STM32F072`)**. Remove any SD card if your H has an SD slot. Calibrations at `0x08018000` are preserved as long as you do not run a full-chip erase.

### Option A: One-Click WebUSB Browser Flasher (Chrome / Edge, Zero Install)
Open **[`docs/index.html`](docs/index.html)** (or host via GitHub Pages `/docs` at `https://uzzambutt.github.io/NanoVNA-DipStickV2/`):
1. Put your NanoVNA-H into DFU mode (hold jog button **in** while switching power on, or `Settings → Firmware` twice).
2. Click **Connect NanoVNA-H (DFU)** *(on Windows, install WinUSB for `STM32 BOOTLOADER` with [Zadig](https://zadig.akeo.ie/) if prompted)*.
3. Optionally click **Backup 128 KB (`h-backup.bin`)** to save your existing flash + calibrations.
4. Load the `.bin` file (or click **Load Latest GitHub Release**) and click **Flash & Verify Firmware**—the flasher validates the STM32F072 vector table, erases only firmware pages below `0x08018000`, verifies every byte, and reboots automatically.

### Option B: `dfu-util` (Windows / macOS / Linux)
```bash
dfu-util -l
dfu-util -d 0483:df11 -a 0 -s 0x08000000:131072 -U h-backup.bin
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D NanoVNA-NS.bin
```

### Option C: STM32CubeProgrammer
1. **USB → Connect**.
2. **Back up:** Address `0x08000000`, Size `0x20000` (128 KB) → **Read** → **Save as** `h-backup.bin`.
3. **Program:** Select `NanoVNA-NS.bin`, Start address `0x08000000` → **Start Programming** (leave **"Full chip erase"** unticked; never modify Option Bytes).

### After Flashing
- Power cycle the NanoVNA-H, verify **`Settings → Generator`** (`Si5351`, `MS5351`, or `SWC5351`), and calibrate `HF ALL`, `VHF/UHF`, `LoRa/33cm`, and `ADS-B/23cm` with your OPEN / SHORT / LOAD kit.
- **Recovery / back to stock:** Hold the jog button while powering on to enter DFU mode and flash `h-backup.bin` or stock [NanoVNA-D](https://github.com/DiSlord/NanoVNA-D/releases).

---

## Building, CI & Testing from Source

### Local Build (`arm-none-eabi-gcc` 13.2.1)
```bash
git clone https://github.com/uzzambutt/NanoVNA-DipStickV2.git
cd NanoVNA-DipStickV2

make clean
make -j4 TARGET=F072 SMITH=1
bash tools/check_lite.sh build/H.elf
```

### Memory Footprint (`TARGET=F072 SMITH=1`, `v2.4.0`)
| Region | Used | Capacity | Free |
|---|---|---|---|
| **Flash** (below calibration storage at `0x08018000`) | `96,790` B | `98,304` B (96 KB) | **`1,514` B** |
| **RAM** (with `.pstack` 640 B & `.mstack` 384 B) | `15,184` B | `16,384` B (16 KB) | **`1,200` B** |
| **USB Symbol Contract & Alignment** (`tools/check_lite.sh`) | — | — | **`0 problem(s)`** |

### GitHub Actions Automated Builds & Releases
[`.github/workflows/release-h.yml`](.github/workflows/release-h.yml) automatically builds `NanoVNA-NS.bin`, verifies `tools/check_lite.sh`, runs `check_argf.py` and `test_chprintf.c`, runs both PC simulators (`dtl_sim_smith` + 48/48 standard `lite_golden.txt`) under AddressSanitizer/UBSan, verifies standard & debug F072 builds, uploads firmware artifacts on every push, and publishes a full **GitHub Release** (`NanoVNA-NS.bin`, `H.bin`, `NanoVNA-NS.bin.sha256`) whenever a `v*` tag is pushed.

### PC Simulator
```bash
cd tools/sim
gcc -O2 -Wall -Wextra -DDT_LITE_SMITH -I../.. -I. -o dtl_sim_smith dtl_sim.c -lm
mkdir -p out_lite && ./dtl_sim_smith
```

---

## Credits & Licenses

- **License:** [GNU General Public License v3.0 (GPLv3)](LICENSE) — same as upstream DipStick and NanoVNA-D.
- **Fork Author:** [NorthernStudios (@uzzambutt)](https://github.com/uzzambutt).
- **Upstream DipStick:** [HamRadioDude/NanoVNA-DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick) and all upstream DipStick contributors.
- **Base Firmware:** [NanoVNA-D](https://github.com/DiSlord/NanoVNA-D) by DiSlord, based on [NanoVNA](https://github.com/ttrftech/NanoVNA) by edy555 (ttrftech).
- **Fonts:** Atkinson Hyperlegible by the Braille Institute (SIL Open Font License 1.1) and Ohm glyph from DejaVu Sans; see [`vna_modules/FONTS-LICENSE.md`](vna_modules/FONTS-LICENSE.md).
- **Original NanoVNA-D documentation:** [`doc/README-NanoVNA-D.md`](doc/README-NanoVNA-D.md).

Not affiliated with RigExpert or any analyzer manufacturer. The NanoVNA outputs a very low-power signal and must never be connected to an active transmitter.
