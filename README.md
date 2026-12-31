# SpecStik

**So easy a "Ham Radio Dude" could do it.**

SpecStik is firmware for the tinySA spectrum analyzer. It adds large, simple screens for the jobs hams do most: checking a transmitter's power and harmonics, scanning a band, sorting real signals from fake ones, testing a receiver and hunting down RFI. On the Ultra all the normal tinySA menus are still there, one tap away; on the original tinySA a script switches to the stock firmware and back.

It works on both models:

| Model | Chip | Screen | File |
|---|---|---|---|
| tinySA (Basic) | STM32F072 | 2.8" 320x240 | `SpecStik-Basic-<version>.bin` |
| tinySA Ultra / Ultra+ | STM32F303 | 4" 480x320 | `SpecStik-Ultra-<version>.bin` |

SpecStik is built on the [tinySA firmware](https://github.com/erikkaashoek/tinySA) by Erik Kaashoek. Its screen and font code comes from [DipStick](https://github.com/HamRadioDude/NanoVNA-DipStick), the easy firmware for the NanoVNA.

> ## tinySA Basic: use 0.4.0-pre or later
>
> The first Basic builds (0.1.0-pre to 0.2.1-pre) gave a **white screen** on a real tinySA Basic and were withdrawn. See [issue #1](https://github.com/HamRadioDude/SpecStik/issues/1). The Basic was reworked as a SpecStik-only firmware, and a tester has confirmed that 0.4.0-pre starts and runs on a real unit.
>
> If a build does not start: hold the jog switch while switching the tinySA on to enter DFU mode, then flash a stock tinySA `.bin`. The unit is not harmed.

> **Test build.** Testers have run SpecStik on the original tinySA and on the Ultra ZS405, Ultra+ ZS406 and Ultra+ ZS407, and compared its readings with calibrated analyzers: most were within about 1 dB (see [Tested models](#tested-models)). That is a small number of units, so treat PASS / CHECK / FAIL as a guide and check anything that matters a second way. Please report anything odd (see [Bugs and ideas](#bugs-and-ideas)).

![Home screen, tinySA Ultra](docs/screenshots/ultra/01-home.png)

## What's on the Home screen

| Screen | What it does |
|---|---|
| **Check my radio** (TX Check) | Shows your transmitter's power in watts and its harmonics in dBc (2nd to 5th on the Ultra, 2nd and 3rd on the Basic), with PASS / CHECK / FAIL against the US FCC 97.307 limits. It tells you how much attenuation to use, and the whole screen turns red if the signal is strong enough to harm the tinySA. Bands come in groups (HF, VHF / UHF, Other radios such as GMRS, MURS, Marine and CB); **Custom** takes any frequency. On amateur bands pass / fail uses the FCC or, in Settings, CEPT limits. Where those give no number (above 225 MHz under FCC), and for radios that aren't on a ham band, it judges by the international guide (43 + 10 log P, at most 70 dBc) and says so on screen. A harmonic that is lost in the tinySA's own noise is shown as "under" a level or "can't see it", never scored as if it were the radio's, and a carrier that is too weak says how far off it is. |
| **Is it real?** | Tap a signal and the tinySA runs three quick tests. The answer is REAL SIGNAL, OVERLOAD (made inside the tinySA by a strong signal), INSIDE THE tinySA, or IMAGE / SPUR. |
| **Scan a band** | Pick a ham band (160m to 33cm; the Ultra also has 23cm and 13cm), see the spectrum, and tap to put a marker on a signal. |
| **Test a receiver** | A test signal for receivers, set in S-units or typed in dBm: S9 is -73 dBm below 30 MHz and -93 dBm above. Set the frequency, choose AM or FM, and turn it on or off. **Custom** in the band list takes any frequency. |
| **Find noise** (RFI hunt) | A big meter with max hold and "hotter / colder" to help you walk toward a noise source. On the Ultra the LNA is on, and an optional tone rises in pitch as the signal gets stronger. **Custom range** leaves out strong stations such as FM broadcast. |
| **Calibrate** | Guided Level Cal, Self Test and Touch Cal; the original tinySA also has Level Cal for the HIGH jack, Touch Test and Frequency cal. |
| **Settings** | A list with the current value beside each row: colour theme, **Screen** (portrait, flipped or landscape), brightness, sound and Ultra mode (Ultra), **Limits** (FCC or CEPT), **Firmware** (update mode) and **Factory reset** (for when the trace is a flat line). |
| **Help** | Tap the **?** in the top bar of any screen for a short page about that screen. Tap the **DT** mark at the top left to go straight Home. |
| **Manual** | A range of your own: type a start and stop frequency, set attenuation and RBW. Also reached from **Custom** in Scan a band. |
| **Expert** (Ultra) | The normal tinySA screens and menus. It asks before it opens them. To come back, choose **SPECSTIK** at the top of the main menu. |
| **About** (in Settings) | Version, credits, and QR codes for Buy Me a Coffee and the Dude Tested YouTube channel. |

SpecStik is held upright, like a phone, with the jacks at the top; **Settings > Screen** flips it or turns it sideways. Check my radio is always sideways, to fit its harmonics table.

There are five colour themes, the same five as DipStick, chosen in Settings: **Day** (white with blue, the default), **DT** (black with yellow), **Night** (black with red), **CB safe** (colour-blind safe) and **Phosphor** (green on black). The top bar of every screen shows the battery level (a rough percentage worked out from the battery voltage) and whether Level Cal has been done: **CAL OK** or **NO CAL**.

| Day | DT | Night | CB safe | Phosphor |
|---|---|---|---|---|
| ![](docs/screenshots/ultra/01-home.png) | ![](docs/screenshots/ultra/01b-home-dt.png) | ![](docs/screenshots/ultra/01c-home-night.png) | ![](docs/screenshots/ultra/01e-home-cb-safe.png) | ![](docs/screenshots/ultra/01d-home-phosphor.png) |

Every screen works by touch. **Back** is always the key at the bottom right. You can also use the jog switch: up and down move the highlight, a press selects, and a long press goes Back.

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

On the Ultra, the next time you open it, it offers "Same setup as last time?" so a re-check takes two taps.

A red result isn't always the radio's fault. Too much signal can make harmonics inside the tinySA itself, and an attenuator that isn't the value printed on it throws the reading off. Check those before blaming the radio.

The limits are the US rules for transmitters installed after 2003:

- under 30 MHz: 43 dB below the carrier
- 30 to 225 MHz: 60 dB below the carrier; for 25 W and less, 40 dB below and no more than 25 µW, or anything at or under 10 µW

Above 225 MHz there's no fixed US limit, so SpecStik judges by the international guide (43 + 10 log P, at most 70 dBc) and says so. The same guide is used for radios that aren't on a ham band. Check your own country's rules.

### Scan a band, Is it real?, Find noise, Test a receiver

| Scan a band | Is it real? | Find noise | Test a receiver |
|---|---|---|---|
| ![](docs/screenshots/ultra/08-band-scan.png) | ![](docs/screenshots/ultra/09-is-it-real.png) | ![](docs/screenshots/ultra/12-rfi-hunt.png) | ![](docs/screenshots/ultra/11-signal-gen.png) |

How **Is it real?** decides:

1. It measures the signal, then measures again with 10 dB of the tinySA's own attenuator switched in. The tinySA corrects its readings for its attenuator, so a real signal reads the same both times.
   - If the reading drops by more than 3 dB, the signal is an overload product, made inside the tinySA by a strong signal.
   - If the reading rises, the signal doesn't come from the antenna.
2. It turns spur reduction on, which shifts the tinySA's IF. If the signal disappears, it's an image or spur.


## Ultra and Basic: why they are different

**The rule: SpecStik should add to your tinySA and take nothing away.** How that works out depends on how much room the model has.

| | tinySA Ultra / Ultra+ | tinySA Basic |
|---|---|---|
| Memory for programs (flash) | 240 KB, about 35 KB free with the stock firmware | 116 KB, about 6 KB free with the stock firmware |
| How SpecStik fits | **Added on top.** Every stock screen, menu and feature is still there under **Expert**. | **SpecStik takes over the screen**, the way DipStick does on the NanoVNA. There is no room for both. |
| What you get | All SpecStik screens, plus the complete stock firmware | All SpecStik screens, **Manual** with the HIGH jack as well, and extra calibration screens (Level Cal for the HIGH jack, Touch Test, Frequency cal). The stock menus are not included. |
| PC control over USB | Unchanged | Unchanged |
| Going back to stock | Not needed: Expert. Or `stock.bat`, or flash a stock `.bin` | `stock.bat` in the Windows kit, or flash a stock `.bin` |

On the Ultra nothing is lost: SpecStik is built with the stock firmware's own compiler settings, all stock features are compiled in, and the SpecStik screens use no more stack than the stock screens do.

On the Basic the chip is nearly full before SpecStik is added. The first Basic builds squeezed both in by compiling everything for size and leaving out some stock features. That is what stopped them from starting on real hardware (issue #1). The Basic build is now SpecStik only:

- The stock screens and menus are not in the build. That frees about 27 KB of flash and 1.6 KB of RAM.
- Everything else from the stock firmware is in, built with the stock compiler settings: the measuring code, the USB commands for PC control, and the features the first builds had dropped.
- The jobs the stock menus did have their own SpecStik screens: **Manual** for setting the analyzer by hand, and **Settings** for Level Cal (both jacks), Self Test, Touch Cal and Touch Test, Frequency cal, update mode (DFU) and factory reset.
- The Basic now uses the same DipStick font as the Ultra.
- The sweep thread has more stack than in the stock firmware (1024 bytes instead of 768), and SpecStik's deepest drawing uses less of it than the stock screens did.

What is not on the Basic's screen: the waterfall, extra traces, presets, the special measurement modes and the deep expert tuning (correction curves, IF frequency, scan speed and the like). Those remain reachable from a PC over USB where the stock firmware offers a command for them. If you need them on the screen, the stock firmware is one flash away, and you can switch back and forth as often as you like.

| Home | Check my radio | Manual | Settings |
|---|---|---|---|
| ![](docs/screenshots/basic/01-home.png) | ![](docs/screenshots/basic/06-tx-live.png) | ![](docs/screenshots/basic/18-manual.png) | ![](docs/screenshots/basic/13-settings.png) |

**New here? Read the [user manual](docs/SpecStik-User-Manual.pdf)** (PDF, 30 pages): the one safety rule, which file for which tinySA, how to install, and every job step by step with pictures.

The [user guide](docs/USER-GUIDE.md) explains every screen and how to install, test and go back.

All screenshots are in [docs/screenshots](docs/screenshots).

## Install

Your settings, calibration and presets stay as they are when you install SpecStik.

**On Windows, the easy way:** download `SpecStik-(version)-Windows-kit.zip` from the [releases page](https://github.com/HamRadioDude/SpecStik/releases), choose Extract All, and double-click `install.bat`. The kit has SpecStik for both models. It saves a full backup of the tinySA first and only installs if the backup saved. `restore.bat` puts a backup back, and `stock.bat` switches to the stock tinySA firmware (calibration kept), which is also a quick way to tell a SpecStik problem from a tinySA one. The kit includes dfu-util 0.11 (GPL v2) and libusb (LGPL 2.1), with their source on the 0.8.0-test release. The scripts are in [tools/windows-kit](tools/windows-kit). The [user manual](docs/SpecStik-User-Manual.pdf) has the steps with what to do if it stops.

> [!NOTE]
> Windows Defender flagged an earlier SpecStik kit as `Trojan:Script/Wacatac.B!ml` ([#18](https://github.com/HamRadioDude/SpecStik/issues/18)). That was a false alarm from Defender's machine-learning guess (the `!ml`), which often trips on new zips with scripts in them. Microsoft has since reviewed the kit and removed the detection. Each new kit is a new zip, so one could be flagged again; #18 has Microsoft's steps for clearing an old detection. The kit holds only plain-text `.bat` scripts you can read first, the firmware, and dfu-util and libusb unchanged. Check the zip against the SHA-256 on the release page. If Defender blocks it, please say so in #18 rather than turning Defender off, or install the `.bin` with any DFU tool instead.

**On Linux or a Mac:** `sh install.sh` in [tools/unix](tools/unix) does the same job with `dfu-util`: copy first, then install, and `stock` and `restore` too. It is new and has not yet been run on a real tinySA; see [issue #39](https://github.com/HamRadioDude/SpecStik/issues/39).

**tinySA Ultra, from the SD card:**

1. Copy `SpecStik-Ultra-<version>.bin` to the root folder of the SD card. You can do this on the tinySA itself with STORAGE > USB DISK; eject the drive when the copy is done.
2. Choose STORAGE > UPDATE FIRMWARE, pick the file and confirm.
3. Wait about 10 seconds while it restarts. Don't switch the tinySA off or remove the card during the update.

**Either model, over USB (DFU):**

1. Put the tinySA in DFU mode: CONFIG > DFU, or hold the jog button while switching it on.
2. Flash the file with dfu-util, or with any tool that can program STM32 DFU devices:

       dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D SpecStik-Ultra-<version>.bin

To go back to the stock firmware, flash a stock tinySA `.bin` the same way.

Check the download against `SHA256SUMS-<version>.txt` from the release:

    sha256sum -c SHA256SUMS-<version>.txt

## Build

    git clone --recursive https://github.com/HamRadioDude/SpecStik.git
    cd SpecStik
    ./ss_build.sh            # both models -> release/

You need `make` and the compiler the tinySA firmware is developed with: **Arm GNU Toolchain 11.3.Rel1** (`arm-none-eabi-gcc` 11.3.1; see [README-tinySA.md](README-tinySA.md)). The build script refuses other versions unless you set `SS_ANY_GCC=1`, because other versions have not been tested on hardware. The build uses UTC and the last commit's time, so the same source always gives the same `.bin`.

The build flags are the stock firmware's own, unchanged. Only SpecStik's own screen code is compiled for size, with the same `#pragma` the stock firmware uses for its own screens. Building the whole firmware with `-Os` stops the Basic from starting (issue #1).

SpecStik draws its screens from the top of the sweep thread (`ss_poll()` in `main.c`), not from inside `draw_all()`, so it adds nothing to the deepest stack use of the stock firmware.

### See the screens on a PC

    make -C tools/sim        # -> tools/sim/out/basic, tools/sim/out/ultra

The simulator runs the real screen code (`ss_ui.c`) against a picture of the screen, with made-up sweep data. The screenshots on this page come from it. It needs a C compiler and Python 3 with Pillow.

### Where the code is

| File | What |
|---|---|
| `ss_ui.c` | All SpecStik screens. It's included from `ui.c`; the hooks are in `ui_process()`, `draw_all()` and the sweep thread start. |
| `dt_fonts.c`, `dt_fonts_basic.c`, `dt_fonts.h`, `tools/dtfont.py` | Anti-aliased fonts from DipStick, at the sizes for each screen, and their generator. |
| `dt_qr.c`, `dt_qr.h`, `tools/dtqr.py` | The About screen's QR codes, from DipStick. |
| `tools/sim/` | PC simulator. |
| `ss_build.sh`, `tools/fw_crc.py` | Release build. The script also sets the CRC that the Ultra's SD card update checks. |

SpecStik keeps its own few settings (last band, attenuation, radio power, tone) in a spare word of the tinySA config, so the config layout is unchanged.

## Which tinySA?

SpecStik runs on every model the stock tinySA firmware (V1.4345) supports. The Ultra file works out which Ultra it's on, the same way the stock firmware does.

| Model | Hardware | File | Tested on hardware? |
|---|---|---|---|
| tinySA (Basic) | all versions | SpecStik-Basic | 0.8.3-test on a v0.3 unit: every screen on the checklist, Self Test, and readings within about 1 dB of a calibrated analyzer on the LOW jack. The HIGH jack read 4 dB low at one point; more checks wanted. |
| tinySA Ultra ZS405 | V0.4.5.1 | SpecStik-Ultra | 0.8.3-test on three units: starts with calibration kept, readings within about 1 dB of a calibrated analyzer, SD card update works. |
| tinySA Ultra+ ZS406 | V0.4.6 | SpecStik-Ultra | 0.6.1-pre and later: starts and runs. One unit read about 2 dB low; being looked into. |
| tinySA Ultra+ ZS407 | V0.5.4 | SpecStik-Ultra | 0.8.3-test on two units: readings within about 1 dB of a calibrated analyzer, watts and harmonics checked. 0.8.4-test: SD card update to stock and back. 0.8.5-test: Touch Cal, and Check my radio's handling of harmonics in the noise and of a weak carrier. |

**Have one of these? Please try SpecStik and report back in [Issues](../../issues)**, even if everything works. Copies and clones aren't supported.

## Bugs and ideas

**Bug reports and feature requests: please use [GitHub Issues](../../issues)**, not YouTube comments or email. Everything stays in one place, nothing gets forgotten, and others can see what's already reported or planned.

Include your model (Basic, Ultra or Ultra+), its hardware version (CONFIG > VERSION) and the SpecStik version (Home screen, top right).

**Want to help test?** [docs/TESTING.md](docs/TESTING.md) is a step-by-step list for each new release. No test equipment needed for most of it.

## Support

SpecStik is free. If it helps you, you can [buy me a coffee](https://buymeacoffee.com/hamradiodude) and [subscribe to Dude Tested on YouTube](https://www.youtube.com/@DudeTested). It keeps projects like this going. Both QR codes are also on the About screen.

## Credits and licence

- tinySA firmware: Erik Kaashoek, <https://github.com/erikkaashoek/tinySA>
- NanoVNA firmware, which the tinySA firmware grew from: edy555
- DipStick screen and font code: <https://github.com/HamRadioDude/NanoVNA-DipStick>
- Everyone who tested, reported bugs, sent code and ideas: see [CONTRIBUTORS.md](CONTRIBUTORS.md)

SpecStik is free software under the GNU General Public License v3 or later; see [LICENSE](LICENSE). It comes with no warranty.

**Dude Tested** · 73

The fonts are converted from Atkinson Hyperlegible (SIL Open Font License 1.1) and DejaVu Sans; see [FONTS-LICENSE.md](FONTS-LICENSE.md). "tinySA" is the name of Erik Kaashoek's product. SpecStik is an independent firmware and is not made or supported by the tinySA project.
