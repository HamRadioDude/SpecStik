# SpecStik

**So easy a "Ham Radio Dude" could do it.**

SpecStik is firmware for the tinySA spectrum analyzer. It adds large, simple screens for the jobs hams do most: checking a transmitter's power and harmonics, scanning a band, sorting real signals from fake ones, testing a receiver and hunting down RFI. All the normal tinySA menus are still there, one tap away.

It works on both models:

| Model | Chip | Screen | File |
|---|---|---|---|
| tinySA (Basic) | STM32F072 | 2.8" 320x240 | `SpecStik-Basic-<version>.bin` |
| tinySA Ultra / Ultra+ | STM32F303 | 4" 480x320 | `SpecStik-Ultra-<version>.bin` |

SpecStik is built on the [tinySA firmware](https://github.com/erikkaashoek/tinySA) by Erik Kaashoek. Its screen and font code comes from [DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick), the easy firmware for the NanoVNA.

> ## ⚠️ tinySA Basic: do not flash
>
> Every Basic build so far (0.1.0-pre, 0.2.0-pre, 0.2.1-pre) gives a **white screen** on a real tinySA Basic. See [issue #1](https://github.com/HamRadioDude/SpecStik/issues/1). The Basic files have been removed from the releases until a fixed build has been tested on hardware.
>
> If you flashed one: hold the jog switch while switching the tinySA on to enter DFU mode, then flash a stock tinySA `.bin`. The unit is not harmed.
>
> The Ultra build has not been tested on hardware yet. It uses the same compiler settings that broke the Basic, so treat it with care and please report what you see.

> **Pre-release.** The screens have been checked in a PC simulator but not yet on every hardware version. Please report anything odd (see [Bugs and ideas](#bugs-and-ideas)).

![Home screen, tinySA Ultra](docs/screenshots/ultra/01-home.png)

## What's on the Home screen

| Screen | What it does |
|---|---|
| **Check my radio** (TX Check) | Shows your transmitter's power in watts and its harmonics in dBc (2nd to 5th on the Ultra, 2nd and 3rd on the Basic), with PASS / CHECK / FAIL against the US FCC 97.307 limits. It tells you how much attenuation to use, and the whole screen turns red if the signal is strong enough to harm the tinySA. |
| **Is it real?** | Tap a signal and the tinySA runs three quick tests. The answer is REAL SIGNAL, OVERLOAD (made inside the tinySA by a strong signal), INSIDE THE tinySA, or IMAGE / SPUR. |
| **Scan a band** | Pick a ham band (160m to 33cm; the Ultra also has 23cm and 13cm), see the spectrum, and tap to put a marker on a signal. |
| **Test a receiver** | A test signal for receivers, set in S-units: S9 is -73 dBm below 30 MHz and -93 dBm above. Set the frequency, choose AM or FM, and turn it on or off. |
| **Find noise** (RFI hunt) | A big meter with max hold and "hotter / colder" to help you walk toward a noise source. On the Ultra the LNA is on, and an optional tone rises in pitch as the signal gets stronger. |
| **Fix / calibrate** (Health check) | Guided Level Cal, Self Test, Touch Cal, and "Fix my tinySA" (factory reset, for when the trace is a flat line). |
| **Expert** | The normal tinySA screens and menus. To come back, choose **SPECSTIK** at the top of the main menu. |
| **About** | Credits, QR codes for Buy Me a Coffee and the Dude Tested YouTube channel, and the colour theme. |

There are three colour themes, switched with the Theme button on the About screen: **Day** (white with blue, the default), **Dark** (black with yellow) and **Blue**. Day and Dark use DipStick's colours.

| Day | Dark | Blue |
|---|---|---|
| ![](docs/screenshots/ultra/01-home.png) | ![](docs/screenshots/ultra/01b-home-dark.png) | ![](docs/screenshots/ultra/01c-home-blue.png) |

Every screen works by touch. You can also use the jog switch: up and down move between buttons, a press selects, and a long press goes Back.

### Check my radio (TX Check)

| 1. Radio power | 2. Attenuators | 3. Live |
|---|---|---|
| ![](docs/screenshots/ultra/02-tx-power.png) | ![](docs/screenshots/ultra/03-tx-atten.png) | ![](docs/screenshots/ultra/06-tx-live.png) |

**Never connect a radio directly to the tinySA.** Put a 30 dB attenuator on the tinySA and add power attenuators rated for the full transmit power in front of it. Check my radio suggests a total (about 50 dB for 5 W, up to 65 dB for 100 W), which puts the tinySA input near -15 dBm, the level the [tinySA wiki](https://tinysa.org/wiki/pmwiki.php?n=Main.Transmitters) recommends for measuring harmonics. Use FM or CW so the carrier is steady.

The answer comes first, in one bar across the top: YOUR RADIO LOOKS CLEAN, CLOSE TO THE LIMIT or HARMONICS TOO STRONG. Under it are the watts and each harmonic with its own verdict:

- **PASS** (green): it meets the limit.
- **CHECK** (orange): it misses the limit by 3 dB or less. That's close enough that the setup could be to blame, so add 10 dB of attenuation and measure again.
- **FAIL** (red): it misses the limit by more than 3 dB.

| PASS and CHECK | FAIL |
|---|---|
| ![](docs/screenshots/ultra/06-tx-live.png) | ![](docs/screenshots/ultra/06b-tx-fail.png) |

On the Ultra, the next time you open it, it offers "Same setup as last time?" so a re-check takes two taps. On the Basic, an arrow at the edge of the screen points at the jack to use (LOW or HIGH).

A red result isn't always the radio's fault. Too much signal can make harmonics inside the tinySA itself, and an attenuator that isn't the value printed on it throws the reading off. Check those before blaming the radio.

The limits are the US rules for transmitters installed after 2003:

- under 30 MHz: 43 dB below the carrier
- 30 to 225 MHz: 60 dB below the carrier; for 25 W and less, 40 dB below and no more than 25 µW, or anything at or under 10 µW

Above 225 MHz there's no fixed US limit, so SpecStik shows the dBc value only. Check your own country's rules.

### Scan a band, Is it real?, Find noise, Test a receiver

| Scan a band | Is it real? | Find noise | Test a receiver |
|---|---|---|---|
| ![](docs/screenshots/ultra/08-band-scan.png) | ![](docs/screenshots/ultra/09-is-it-real.png) | ![](docs/screenshots/ultra/12-rfi-hunt.png) | ![](docs/screenshots/ultra/11-signal-gen.png) |

How **Is it real?** decides:

1. It measures the signal, then measures again with 10 dB of the tinySA's own attenuator switched in. The tinySA corrects its readings for its attenuator, so a real signal reads the same both times.
   - If the reading drops by more than 3 dB, the signal is an overload product, made inside the tinySA by a strong signal.
   - If the reading rises, the signal doesn't come from the antenna.
2. It turns spur reduction on, which shifts the tinySA's IF. If the signal disappears, it's an image or spur.

On the Basic it also warns about multiples of 48 MHz, which is the tinySA's own clock.

### tinySA Basic

The Basic gets the same screens with its own fonts.

| Home | Check my radio | Scan a band |
|---|---|---|
| ![](docs/screenshots/basic/01-home.png) | ![](docs/screenshots/basic/06-tx-live.png) | ![](docs/screenshots/basic/08-band-scan.png) |

The Basic's flash memory was full. To make room for SpecStik, these rarely used Expert extras are left out of the Basic build: curve edit, linearity, quasi-peak, channel power, listen, the level line, remote desktop (live screen mirroring to a PC; screen captures still work) and the one-letter fast USB commands (the normal USB commands are unchanged). Everything else in the normal tinySA menus is unchanged. The Ultra keeps all of its features.

The Basic also uses the stock tinySA fonts rather than the DipStick fonts, and has no Home icons or "same as last time" screen: they wouldn't fit in its flash.

On the Basic, bands above 350 MHz use the **HIGH** jack (an arrow on the screen points at the jack). Harmonics are measured on the LOW input only, so they're shown up to 350 MHz.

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

    git clone --recursive https://github.com/HamRadioDude/SpecStik.git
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
| `dt_qr.c`, `dt_qr.h`, `tools/dtqr.py` | The About screen's QR codes, from DipStick. |
| `tools/sim/` | PC simulator. |
| `ss_build.sh`, `tools/fw_crc.py` | Release build. The script also sets the CRC that the Ultra's SD card update checks. |

SpecStik keeps its own few settings (last band, attenuation, radio power, tone) in a spare word of the tinySA config, so the config layout is unchanged.

## Which tinySA?

SpecStik runs on every model the stock tinySA firmware (V1.4345) supports. The Ultra file works out which Ultra it's on, the same way the stock firmware does.

| Model | Hardware | File | Tested on hardware? |
|---|---|---|---|
| tinySA (Basic) | all versions | SpecStik-Basic | **white screen, do not flash** ([#1](https://github.com/HamRadioDude/SpecStik/issues/1)) |
| tinySA Ultra ZS405 | V0.4.5.1 | SpecStik-Ultra | not yet |
| tinySA Ultra+ ZS406 | V0.4.6 | SpecStik-Ultra | not yet |
| tinySA Ultra+ ZS407 | V0.5.4 | SpecStik-Ultra | not yet |

**Have one of these? Please try SpecStik and report back in [Issues](../../issues)**, even if everything works. Copies and clones aren't supported.

## Bugs and ideas

**Bug reports and feature requests: please use [GitHub Issues](../../issues)**, not YouTube comments or email. Everything stays in one place, nothing gets forgotten, and others can see what's already reported or planned.

Include your model (Basic, Ultra or Ultra+), its hardware version (CONFIG > VERSION) and the SpecStik version (Home screen, top right).

## Support

SpecStik is free. If it helps you, you can [buy me a coffee](https://buymeacoffee.com/hamradiodude) and [subscribe to Dude Tested on YouTube](https://www.youtube.com/@DudeTested). It keeps projects like this going. Both QR codes are also on the About screen.

## Credits and licence

- tinySA firmware: Erik Kaashoek, <https://github.com/erikkaashoek/tinySA>
- NanoVNA firmware, which the tinySA firmware grew from: edy555
- DipStick screen and font code: <https://github.com/HamRadioDude/NanoVNA-DipStick>

SpecStik is free software under the GNU General Public License v3 or later; see [LICENSE](LICENSE). It comes with no warranty.

**Dude Tested** · 73

The fonts are converted from Atkinson Hyperlegible (SIL Open Font License 1.1) and DejaVu Sans; see [FONTS-LICENSE.md](FONTS-LICENSE.md). "tinySA" is the name of Erik Kaashoek's product. SpecStik is an independent firmware and is not made or supported by the tinySA project.
