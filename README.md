# SpecStik

**So easy, a ham radio dude can do it.**

SpecStik is firmware for the tinySA spectrum analyzer. It adds large, simple screens for the jobs hams do most: checking a transmitter's power and harmonics, scanning a band, sorting real signals from fake ones, testing a receiver and hunting down RFI. All the normal tinySA menus are still there, one tap away.

It works on both models:

| Model | Chip | Screen | File |
|---|---|---|---|
| tinySA (Basic) | STM32F072 | 2.8" 320x240 | `SpecStik-Basic-<version>.bin` |
| tinySA Ultra / Ultra+ | STM32F303 | 4" 480x320 | `SpecStik-Ultra-<version>.bin` |

SpecStik is built on the [tinySA firmware](https://github.com/erikkaashoek/tinySA) by Erik Kaashoek. Its screen and font code comes from [DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick), the easy firmware for the NanoVNA.

> **Pre-release.** The screens have been checked in a PC simulator but not yet on every hardware version. Please report anything odd (see [Bugs and ideas](#bugs-and-ideas)).

![Home screen, tinySA Ultra](docs/screenshots/ultra/01-home.png)

## What's on the Home screen

| Screen | What it does |
|---|---|
| **TX Check** | Shows your transmitter's power in watts and its 2nd and 3rd harmonics in dBc, with PASS/CHECK against the US FCC 97.307 limits. It tells you how much attenuation to use, and the whole screen turns red if the signal is strong enough to harm the tinySA. |
| **Is It Real?** | Tap a signal and the tinySA runs three quick tests. The answer is REAL SIGNAL, OVERLOAD (made inside the tinySA by a strong signal), INSIDE THE tinySA, or IMAGE / SPUR. |
| **Band Scan** | Pick a ham band (160m to 33cm; the Ultra also has 23cm and 13cm), see the spectrum, and tap to put a marker on a signal. |
| **Signal Gen** | A test signal for receivers, set in S-units: S9 is -73 dBm below 30 MHz and -93 dBm above. Set the frequency, choose AM or FM, and turn it on or off. |
| **RFI Hunt** | A big meter with max hold and "hotter / colder" to help you walk toward a noise source. On the Ultra the LNA is on, and an optional tone rises in pitch as the signal gets stronger. |
| **Health Check** | Guided Level Cal, Self Test, Touch Cal, and "Fix my tinySA" (factory reset, for when the trace is a flat line). |
| **Expert** | The normal tinySA screens and menus. To come back, choose **SPECSTIK** at the top of the main menu. |

Every screen works by touch. You can also use the jog switch: up and down move between buttons, a press selects, and a long press goes Back.

### TX Check

| 1. Radio power | 2. Attenuators | 3. Live |
|---|---|---|
| ![](docs/screenshots/ultra/02-tx-power.png) | ![](docs/screenshots/ultra/03-tx-atten.png) | ![](docs/screenshots/ultra/06-tx-live.png) |

**Never connect a radio directly to the tinySA.** Put a 30 dB attenuator on the tinySA and add power attenuators rated for the full transmit power in front of it. TX Check suggests a total (about 50 dB for 5 W, up to 65 dB for 100 W), which puts the tinySA input near -15 dBm, the level the [tinySA wiki](https://tinysa.org/wiki/pmwiki.php?n=Main.Transmitters) recommends for measuring harmonics. Use FM or CW so the carrier is steady.

The PASS/CHECK limits are the US rules for transmitters installed after 2003: 43 dB below the carrier under 30 MHz; between 30 and 225 MHz, 60 dB, or for 25 W and less, 40 dB and no more than 25 µW. Above 225 MHz there is no fixed US limit, so SpecStik shows the dBc value only. Check your own country's rules.

### Band Scan, Is It Real?, RFI Hunt, Signal Gen

| Band Scan | Is It Real? | RFI Hunt | Signal Gen |
|---|---|---|---|
| ![](docs/screenshots/ultra/08-band-scan.png) | ![](docs/screenshots/ultra/09-is-it-real.png) | ![](docs/screenshots/ultra/12-rfi-hunt.png) | ![](docs/screenshots/ultra/11-signal-gen.png) |

How **Is It Real?** decides:

1. It measures the signal, then measures again with 10 dB of the tinySA's own attenuator switched in. The tinySA corrects its readings for its attenuator, so a real signal reads the same both times.
   - If the reading drops by more than 3 dB, the signal is an overload product, made inside the tinySA by a strong signal.
   - If the reading rises, the signal doesn't come from the antenna.
2. It turns spur reduction on, which shifts the tinySA's IF. If the signal disappears, it's an image or spur.

On the Basic it also warns about multiples of 48 MHz, which is the tinySA's own clock.

### tinySA Basic

The Basic gets the same screens with its own fonts.

| Home | TX Check | Band Scan |
|---|---|---|
| ![](docs/screenshots/basic/01-home.png) | ![](docs/screenshots/basic/06-tx-live.png) | ![](docs/screenshots/basic/08-band-scan.png) |

The Basic's flash memory was full. To make room for SpecStik, these rarely used Expert extras are left out of the Basic build: curve edit, linearity, quasi-peak, channel power, listen and the level line. Everything else in the normal tinySA menus is unchanged. The Ultra keeps all of its features.

On the Basic, bands above 350 MHz use the **HIGH** jack (TX Check tells you which jack to use). Harmonics are measured on the LOW input only, so they're shown up to 350 MHz.

All screenshots are in [docs/screenshots](docs/screenshots).

## Install

Your settings, calibration and presets stay as they are when you install SpecStik.

**tinySA Ultra, from the SD card:**

1. Copy `SpecStik-Ultra-<version>.bin` to the root folder of the SD card. You can do this on the tinySA itself with STORAGE > USB DISK; eject the drive when the copy is done.
2. Choose STORAGE > UPDATE FIRMWARE, pick the file and confirm.
3. Wait about 10 seconds while it restarts. Don't switch the tinySA off or remove the card during the update.

**Either model, over USB (DFU):**

1. Put the tinySA in DFU mode: CONFIG > DFU, or hold the jog button while switching it on.
2. Flash the file with dfu-util, or with any tool that can program STM32 DFU devices:

       dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D SpecStik-Basic-<version>.bin

To go back to the stock firmware, flash a stock tinySA `.bin` the same way.

Check the download against `SHA256SUMS-<version>.txt` from the release:

    sha256sum -c SHA256SUMS-<version>.txt

## Build

    git clone --recursive <this repository>
    cd SpecStik
    ./ss_build.sh            # both models -> release/

You need `gcc-arm-none-eabi` and `make` (see [README-tinySA.md](README-tinySA.md)). The build uses UTC and the last commit's time, so the same source always gives the same `.bin`.

Most of the code is built for size (`-Os`). The radio and LCD drivers keep the stock `-Og` so their timing doesn't change.

### See the screens on a PC

    make -C tools/sim        # -> tools/sim/out/basic, tools/sim/out/ultra

The simulator runs the real screen code (`ss_ui.c`) against a picture of the screen, with made-up sweep data. The screenshots on this page come from it. It needs a C compiler and Python 3 with Pillow.

### Where the code is

| File | What |
|---|---|
| `ss_ui.c` | All SpecStik screens. It's included from `ui.c`; the hooks are in `ui_process()`, `draw_all()` and the sweep thread start. |
| `dt_fonts.c`, `dt_fonts.h` | Anti-aliased fonts from DipStick (Ultra only). |
| `tools/sim/` | PC simulator. |
| `ss_build.sh`, `tools/fw_crc.py` | Release build. The script also sets the CRC that the Ultra's SD card update checks. |

SpecStik keeps its own few settings (last band, attenuation, radio power, tone) in a spare word of the tinySA config, so the config layout is unchanged.

## Bugs and ideas

Please use [GitHub Issues](../../issues) for bug reports and feature requests. Include your model (Basic, Ultra or Ultra+), its hardware version (CONFIG > VERSION) and the SpecStik version (Home screen, top right).

## Credits and licence

- tinySA firmware: Erik Kaashoek, <https://github.com/erikkaashoek/tinySA>
- NanoVNA firmware, which the tinySA firmware grew from: edy555
- DipStick screen and font code: <https://github.com/HamRadioDude/NanoVNA-DipStick>

SpecStik is free software under the GNU General Public License v3 or later; see [LICENSE](LICENSE). It comes with no warranty.

The fonts are converted from Atkinson Hyperlegible (SIL Open Font License 1.1) and DejaVu Sans; see [FONTS-LICENSE.md](FONTS-LICENSE.md). "tinySA" is the name of Erik Kaashoek's product. SpecStik is an independent firmware and is not made or supported by the tinySA project.
