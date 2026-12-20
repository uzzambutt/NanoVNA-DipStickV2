# NanoVNA-NS v2.2 (NanoVNA-H 2.8")

An independent **2.8" NanoVNA-H (`STM32F072`)** firmware by **[NorthernStudios (@uzzambutt)](https://github.com/uzzambutt)**, forked from [NanoVNA-DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick) by HamRadioDude, built on [NanoVNA-D](https://github.com/DiSlord/NanoVNA-D) by DiSlord and the original [NanoVNA](https://github.com/ttrftech/NanoVNA) by edy555.

Turn your 2.8" NanoVNA-H into a handheld portrait RF lab—hold it with the ports on top and run Antenna Check, Tune Mode, SWR (with 1–2 fine zoom & live min envelope), Smith Chart (50 Ω & 75 Ω with live reflection vector), R + jX, Return Loss (LogMag), PORT 2 S21 Through (with `-3 dB` BW/Q & Phase `±180°`), Custom Sweep, L-Match Calculator, CW RF Signal Generator, LCR/SRF Component Meter, TDR Visual Cable Fault Graph, Quartz Crystal Analyzer, Cable Check + 12-band Coax Loss, and Coax Test.

> **Hardware target:** **2.8" NanoVNA-H (`STM32F072`, 128 KB flash)** only. Never flash this `.bin` onto a NanoVNA-H4, F V2, or V2_2.
> **Bug reports & feature requests:** please open an issue on **[uzzambutt/NanoVNA-DipStickV2/issues](https://github.com/uzzambutt/NanoVNA-DipStickV2/issues)** (not on upstream `HamRadioDude/NanoVNA-DipStick`).

| Main Menu (`PAPER`) | Flipper Orange Theme | Smith Chart (`|Γ| / RL`) | About (`NanoVNA-NS v2.2`) |
|---|---|---|---|
| ![Main Menu](doc/dt-lite/menu.png) | ![Flipper Theme](doc/dt-lite/menu-flipper.png) | ![Smith Chart](doc/dt-lite/smith-chart.png) | ![About](doc/dt-lite/about.png) |

---

## Features (`TARGET=F072 SMITH=1`)

### UI, Branding, Themes & Navigation
- **Redesigned Industrial Portrait UI (240×320, ports on top):** Clean hardware-first launcher with custom vector icons, inverted solid-shadow focus pills, dotted scrollbar, tactile keycaps, crisp pixel battery meter, anti-aliased folded-ribbon **`N`** brand logo adapted to every theme, and a **NanoVNA-NS** About page with scannable GitHub profile (`@uzzambutt`) and repo (`NanoVNA-DipStickV2`) QR codes.
- **5 Hardware Themes (`THEME` key on Home or `Settings → Theme`):** **PAPER** (warm off-white + orange accent, default), **FLIPPER** (high-visibility hardware orange + black), **CARBON** (dark matte charcoal + orange), **MONO** (high-contrast monochrome), and **GREEN** (phosphor green).
- **Grouped 4-Tab Band Picker (`Bands`):** Quick segmented tabs for **HF**, **V/U**, **LoRa**, and **SVC** (`Airband`, `MURS`, `Marine`, `GMRS/FRS`, `CB`, `ADS-B 978/1090`), showing calibration status for every band.
- **On-Screen Numeric Keypad:** Type exact target frequencies (MHz/kHz), CW Signal Generator frequencies, custom sweep start/stop limits, or custom coax velocity factor (`0.30–0.99`).
- **`50 Ω / 75 Ω` Port Reference (`Settings → Port Z`)** and **Quick Reference Card (`Settings → Quick Ref`)** with an `SWR ↔ RL ↔ FWD% ↔ REFL%` table plus a live **Dipole (`½λ`) & Quarter-Wave (`¼λ`) Cut-Length Helper** for your active frequency.

### Antenna Analysis & S11 Charts (`PORT 1`)
- **Antenna Check:** Large SWR at target with 5-square rating, best SWR + frequency, **`2:1 BANDWIDTH`**, **`Z (TAP=MATCH)`** one-tap jump to the L-Match calculator, **SHORTEN / LENGTHEN / ON TARGET** hints, ITU region band-plan **MODE** targets, and a live mini-graph (tap for ghost trace).
- **4 Live S11 Charts** (press **CHART** or click the jog wheel to cycle):
  1. **SWR Chart (`1.0–4.0` & Fine `1.0–2.0` Zoom):** Tap the Y-axis to toggle **Fine SWR Zoom (`1.0–2.0`)** with a dashed `1.5:1` line; tap **`[HOLD]` → `[ENV]` → `[CLR]`** to freeze a static snapshot or track a **live best-seen minimum SWR envelope** hands-free; tap **`[MIN]`** to jump to the dip.
  2. **Smith Chart (`50 Ω` & `75 Ω`)** properly re-referenced via `dt_point()` with 2:1 SWR circle, center `Z0` crosshair, live reflection vector footer (**`|Γ|`**, **phase `°`**, **Return Loss `dB`**), impedance `R ± jX`, and live equivalent series **`L` / `C`**.
  3. **R + jX Chart** auto-scaling symmetrically (`±25 Ω` to `±5000 Ω`) with live equivalent **`L` / `C`**.
  4. **Return Loss (`S11 LogMag dB`)** plotted `0` to `-40 dB` with a dashed `-10 dB` (`~2:1 SWR`) line and **`[MIN]`** dip jump.
- **Tune Mode:** Continuous single-frequency sweep with huge SWR, full-width ledger rows with auto-scaling impedance (`Ω` / `kΩ`), **`RL / POWER`** (`dB` + forward %), **`Reflected %`**, **`EQ. L / C`**, **`Z (TAP=MATCH)`**, and SWR bar with best-seen marker.
- **Multi-Band Scan (`Band Scan`):** Toggle between **HF Overview** (`1.5–31 MHz`, 10 HF bands) and **VHF/UHF Scan** (`45–475 MHz`, 9 bands: `6m`, `Airband`, `2m`, `MURS`, `Marine`, `1.25m`, `LoRa 433`, `70cm`, `GMRS/FRS`).

### RF Tools & Bench Instruments (`Main Menu → RF Tools`, all 9 on one page)
- **PORT 2 (`S21`) Through + `-3 dB` BW/Q + Phase (`±180°`):** Measure filters, attenuators, traps, balun/choke isolation, and coax insertion loss (`0` to `-60 dB`, dashed `-3 dB` line). Automatically calculates **`-3 dB` Bandwidth (`BW`) and `Q`-factor** in the hero bar, captures a 1-press **`THRU 0 dB`** baseline in RAM without touching S11 calibrations, jumps to **`[PEAK]`**, and toggles **`[PHS]` / `[MAG]`** for live **S21 Phase (`±180°`)**!
- **CW RF Signal Generator (`Signal Gen (CW)`):** Turns PORT 1 into a handheld Si5351 RF test signal source (`50 kHz – 900 MHz+`) with keypad frequency entry, jog step tuning, `2 / 4 / 6 / 8 mA` drive selector, harmonic mode readout, and safe `TX OFF` default on entry/exit.
- **LCR / Component & SRF Meter (`LCR / SRF Meter`):** Measures unknown inductors, capacitors, chokes, and resistors on PORT 1 (`L/C`, `ESR (R)`, `X`, `Q Factor`, `|Z|`, `Phase °`), automatically detects **Self-Resonant Frequency (`SRF`)** across the sweep, and plots a live reactance sparkline with green `SRF` cursor.
- **Visual Cable Fault Graph (`TDR Fault Graph`):** Runs a Hann-windowed inverse DFT of PORT 1 S11 reflection across distance (`1× / 2× / 4× / 8×` zoom, ft or m), plotting reflection magnitude `|Γ|` vs distance so you can visually spot open/short ends, kinks, splices, and bad connectors. Also opens with 1 tap on the **Cable Check** hero card.
- **Quartz Crystal Analyzer (`Xtal Analyzer`):** Sweeps a quartz crystal across `PORT 1 → PORT 2` on S21 and calculates series resonance **`Fs`**, parallel anti-resonance **`Fp`**, insertion loss **`IL`**, motional series resistance **`Rm`**, **`-3 dB BW`**, and **`Q Factor`**, with a live response graph marking both `Fs` and `Fp`.
- **Custom Frequency Span (`Custom Sweep`):** Type any Start and Stop frequency (or tap presets `HF 1-30`, `FM 88-108`, `VU 50-470`), inspect calibration coverage, and launch straight into **SWEEP**, **S21**, or **CHECK**.
- **L-Match Impedance Calculator (`L-Match Calc`):** Exact textbook Low-Pass and High-Pass L-network component values (`nH`/`µH`/`pF`/`nF`) for step-up (`R < Z0`) and step-down (`R > Z0`) matching at `50 Ω` or `75 Ω`.
- **Coax Test (`Z0` & `VF`):** Measures characteristic impedance (`Z0`) from open + shorted sweeps (no VF needed), plus one-way delay and actual velocity factor when length is given.

### Cable Check, Calibration & PC Link
- **Cable Check:** Length (ft/m) or distance to a short, open/short/loaded detection, `100 MHz` coax loss + `% power kept`, **Custom Velocity Factor (`0.30–0.99`)**, and a **12-band Coax Loss Table** (`160m`–`70cm`).
- **Guided Calibration Wizard:** `PORT 1` arrow + `PORT 2` graphic, `OPEN → SHORT → LOAD` for `HF ALL` (slot 0), `VHF/UHF` (slot 1), and `LoRa/33cm` (slot 2), with automatic wrong-part detection.
- **Full USB PC Link:** Preserves all 15 USB commands required by **NanoVNA-Saver** and **NanoVNA-App** (`tools/check_lite.sh`: `0` contract problems).

---

## Complete NanoVNA-H Screen Gallery (40 Screens, 240×320)

### 1. 5 Hardware Themes (`PAPER`, `FLIPPER`, `CARBON`, `MONO`, `GREEN`)

| PAPER (Default) | FLIPPER Orange | CARBON Dark | MONO | GREEN Phosphor |
|---|---|---|---|---|
| ![PAPER](doc/dt-lite/menu.png) | ![FLIPPER](doc/dt-lite/menu-flipper.png) | ![CARBON](doc/dt-lite/menu-carbon.png) | ![MONO](doc/dt-lite/menu-mono.png) | ![GREEN](doc/dt-lite/menu-green.png) |

### 2. RF Lab, Grouped Bands & Settings

| Main Menu | RF Lab (All 9 Tools) | Grouped Band Picker | Settings |
|---|---|---|---|
| ![Main Menu](doc/dt-lite/menu.png) | ![RF Lab](doc/dt-lite/rf-tools.png) | ![Grouped Band Picker](doc/dt-lite/bands-grouped.png) | ![Settings](doc/dt-lite/settings.png) |

### 3. Antenna Check & Numeric Keypad

| Antenna Check (`PAPER`) | On Target (`✓`) | Antenna Check (`FLIPPER`) | Frequency Keypad |
|---|---|---|---|
| ![Antenna Check](doc/dt-lite/antenna-check.png) | ![On Target](doc/dt-lite/antenna-check-on-target.png) | ![Antenna Check FLIPPER](doc/dt-lite/antenna-check-dt-dark.png) | ![Keypad](doc/dt-lite/keypad-target.png) |

### 4. S11 Charts, Fine `1–2` SWR Zoom & Ghost/Envelope Hold

| SWR Chart (`1–4`) | SWR Fine Zoom (`1–2`) | SWR Ghost / Envelope | Smith Chart (`L/C`) |
|---|---|---|---|
| ![SWR Chart](doc/dt-lite/swr-chart.png) | ![SWR Zoom 1-2](doc/dt-lite/swr-zoom.png) | ![SWR Ghost Hold](doc/dt-lite/swr-ghost.png) | ![Smith Chart](doc/dt-lite/smith-chart.png) |

| R + jX Chart (`L/C`) | Return Loss (`S11 LogMag dB`) |
|---|---|
| ![R + jX Chart](doc/dt-lite/rx-chart.png) | ![LogMag S11](doc/dt-lite/logmag-chart.png) |

### 5. PORT 2 (`S21`) Magnitude (`BW/Q`), S21 Phase, Custom Sweep & L-Match

| S21 Through (`BW/Q`) | S21 Phase (`±180°`) | Custom Frequency Span | L-Match (Step-Up) |
|---|---|---|---|
| ![S21 Through](doc/dt-lite/s21-through.png) | ![S21 Phase](doc/dt-lite/s21-phase.png) | ![Custom Sweep](doc/dt-lite/custom-sweep.png) | ![L-Match Step-Up](doc/dt-lite/match-stepup.png) |

| L-Match (Step-Down) |
|---|
| ![L-Match Step-Down](doc/dt-lite/match-stepdown.png) |

### 6. RF Bench Instruments (Signal Gen, LCR/SRF, TDR Fault Graph, Xtal Analyzer)

| CW RF Signal Generator | LCR / SRF Component Meter | TDR Visual Cable Fault Graph | Quartz Crystal Analyzer |
|---|---|---|---|
| ![CW Signal Gen](doc/dt-lite/siggen.png) | ![LCR / SRF Meter](doc/dt-lite/lcr-meter.png) | ![TDR Fault Graph](doc/dt-lite/tdr-fault.png) | ![Xtal Analyzer](doc/dt-lite/xtal-analyzer.png) |

### 7. Tune Mode & Multi-Band Scan (HF + VHF/UHF)

| Tune Mode (`RL/PWR`, `L/C`) | HF Band Scan (`1.5–31 MHz`) | VHF/UHF Band Scan (`45–475 MHz`) |
|---|---|---|
| ![Tune Mode](doc/dt-lite/tune.png) | ![HF Band Scan](doc/dt-lite/hf-scan.png) | ![VHF/UHF Band Scan](doc/dt-lite/vhf-uhf-scan.png) |

### 8. Cable Check, 12-Band Coax Loss & Coax Test

| Cable Check (Open) | Cable Check (Short Fault) | 12-Band Coax Loss Table | Coax Test (`Z0` & `VF`) |
|---|---|---|---|
| ![Cable Check](doc/dt-lite/cable-check.png) | ![Cable Check Short](doc/dt-lite/cable-short.png) | ![Coax Loss Table](doc/dt-lite/cable-loss-table.png) | ![Coax Test](doc/dt-lite/coax-test.png) |

### 9. Calibration Wizard, Quick Ref (+ Cut Lengths) & About (`NanoVNA-NS v2.2`)

| Calibrate Ranges | PORT 1 OPEN Step | Wrong-Part Warning | Calibrated & Saved |
|---|---|---|---|
| ![Calibrate Ranges](doc/dt-lite/calibrate-setup.png) | ![Calibrate Open](doc/dt-lite/calibrate.png) | ![Wrong Part Warning](doc/dt-lite/calibrate-wrong-part.png) | ![Calibrated](doc/dt-lite/calibrate-done.png) |

| Quick Ref + Dipole/¼λ Cut Lengths | About (`NanoVNA-NS v2.2` + QR Codes) |
|---|---|
| ![Quick Ref](doc/dt-lite/quick-ref.png) | ![About](doc/dt-lite/about.png) |

---

## Controls Quick Reference

| Screen | Jog Up / Down | Jog Press | Jog Long Press | Touch Shortcuts |
|---|---|---|---|---|
| **Lists** (Menu, RF Tools, Bands, Settings) | Move selection | Open / Toggle | Back / Menu | Tap row to select/open; tap 4-tab bar on **Bands** |
| **Antenna Check** | Previous / next band | Cycle MODE | Menu | Tap **TARGET** (keypad); tap **Z** (L-Match); tap mini-graph (**HOLD/ENV/CLR**) |
| **Tune Mode** | Move frequency | Next step size | Menu | Tap **FREQUENCY** (keypad); tap **Z** (L-Match) |
| **SWR / Smith / R+jX / LogMag** | Move marker | Next chart | Menu | Tap plot (marker); tap hero/**`[MIN]`** (dip); tap SWR Y-axis (**1–2 zoom**); tap **`[HOLD]`→`[ENV]`→`[CLR]`** |
| **S21 Through / Phase** | Move marker | Capture **THRU** | Menu | Tap plot (marker); tap **`[PEAK]`** (peak); tap **`[PHS]`/`[MAG]`** (Phase `±180°`) |
| **Signal Gen (CW)** | Step frequency | Toggle **TX ON/OFF** | Menu (TX OFF) | Tap freq box (keypad); tap **STEP** or **DRIVE** rows |
| **LCR / SRF Meter** | Move marker | Jump to dip | Menu | Tap reactance plot (marker); press **SRF** to jump to self-resonance |
| **TDR Fault Graph** | Move cursor | **MEASURE** | Menu | Tap graph (cursor); tap **`[PEAK]`** (fault); tap **`[1x/2x/4x/8x]`** (zoom) |
| **Xtal Analyzer** | — | Capture **THRU** | Menu | Press **SPAN** to set tight crystal span (e.g., `9.99–10.03 MHz`), **THRU** to zero |
| **Band Scan (HF / V/U)** | Move marker | Open band in Check | Menu | Tap hero (dip); press **V/U** or **HF** to switch ranges |
| **Cable Check** | Cycle coax preset | Measure | Menu | Tap hero (open **TDR**); tap **COAX / VF** (custom VF); tap **LOSS** (12-band table) |

---

## Installing on Your 2.8" NanoVNA-H

> **Important:** Only flash **`NanoVNA-NS.bin`** (`build/H.bin`) onto a **2.8" NanoVNA-H (`STM32F072`)**. Remove any SD card if your H has an SD slot. Calibrations at `0x08018000` are preserved as long as you do not run a full-chip erase.

### Option A: One-Click WebUSB Browser Flasher (Chrome / Edge, Zero Install)
Open **[`docs/index.html`](docs/index.html)** (or enable **GitHub Pages → Deploy from branch → `/docs`** in repo Settings to host it at `https://uzzambutt.github.io/NanoVNA-DipStickV2/`):
1. Put your NanoVNA-H into DFU mode (hold jog button **in** while switching power on, or `Settings → Firmware` twice).
2. Click **Connect NanoVNA-H (DFU)** *(on Windows, install WinUSB for `STM32 BOOTLOADER` with [Zadig](https://zadig.akeo.ie/) if prompted)*.
3. Optionally click **Backup 128 KB (`h-backup.bin`)** to save your existing flash + calibrations.
4. Load the `.bin` file (or click **Load Latest GitHub Release**) and click **Flash & Verify Firmware**—the flasher validates the STM32F072 vector table, erases only firmware pages below `0x08018000`, verifies every byte, and reboots automatically.

### Option B: `dfu-util` (Windows / macOS / Linux)
```bash
dfu-util -l
dfu-util -d 0483:df11 -a 0 -s 0x08000000:131072 -U h-backup.bin
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D build/H.bin
```

### Option C: STM32CubeProgrammer
1. **USB → Connect**.
2. **Back up:** Address `0x08000000`, Size `0x20000` (128 KB) → **Read** → **Save as** `h-backup.bin`.
3. **Program:** Select `build/H.bin`, Start address `0x08000000` → **Start Programming** (leave **"Full chip erase"** unticked; never modify Option Bytes).

### After Flashing
- Power cycle the NanoVNA-H, verify **`Settings → Generator`** (`Si5351` or `MS5351`), and calibrate `HF ALL`, `VHF/UHF`, and `LoRa/33cm` with your OPEN / SHORT / LOAD kit.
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

### Memory Footprint (`TARGET=F072 SMITH=1`)
| Region | Used | Capacity | Free |
|---|---|---|---|
| **Flash** (below calibration storage at `0x08018000`) | `94,134` B | `98,304` B (96 KB) | **`4,170` B** |
| **RAM** (with bumped `.pstack` 640 B & `.mstack` 384 B) | `14,960` B | `16,384` B (16 KB) | **`1,424` B** |
| **USB Symbol Contract & Alignment** (`tools/check_lite.sh`) | — | — | **`0 problem(s)`** |

### GitHub Actions Automated Builds & Releases
[`.github/workflows/release-h.yml`](.github/workflows/release-h.yml) automatically builds `NanoVNA-NS.bin`, checks `tools/check_lite.sh`, runs both PC simulators under AddressSanitizer/UBSan, uploads the firmware artifact on every push, and publishes a full **GitHub Release** (`.bin` + `.sha256`) whenever you push a version tag (e.g. `git tag v2.0.0 && git push origin v2.0.0`).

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
