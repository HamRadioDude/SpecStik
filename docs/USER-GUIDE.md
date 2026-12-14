# SpecStik user guide

There is also an illustrated [user manual](SpecStik-User-Manual.pdf) (PDF) with pictures of every screen.

SpecStik is firmware for the tinySA spectrum analyzer that puts the common ham radio jobs on big, plain buttons. This guide covers what it does, how to install it, how to use each screen, and how to go back to the stock firmware.

> **SpecStik is a pre-release.** It has started and run on one real tinySA Basic and one real tinySA Ultra, each reported by a tester, but nobody has checked its readings against other test equipment yet. Treat every reading as unconfirmed until testers report back. See [Which tinySA do I have, and what do I get?](#which-tinysa-do-i-have-and-what-do-i-get)

## The one safety rule

**Never connect a transmitter straight to the tinySA.** The input can take very little power, and a handheld radio is thousands of times too strong. Always put attenuators between the radio and the tinySA. The Check my radio screen tells you how much you need.

## Which tinySA do I have, and what do I get?

Look at the screen size: the **Basic** has a 2.8 inch screen, the **Ultra** and **Ultra+** have a 4 inch screen. For the exact hardware version, choose CONFIG > VERSION in the stock menus.

SpecStik follows one rule: **it should add to your tinySA and take nothing away.** What that means depends on the model, because the two have very different amounts of memory.

### tinySA Ultra and Ultra+ (ZS405, ZS406, ZS407): SpecStik is added on top

The Ultra has room to spare, so SpecStik sits on top of the complete stock firmware.

- You get every SpecStik screen.
- Every stock screen, menu and feature is still there. Tap **Expert** on the Home screen to reach them, and choose **SPECSTIK** at the top of the stock menu to come back.
- Your settings, calibration and presets are kept.
- PC control over USB works as before.

### tinySA Basic: SpecStik takes over the screen

The Basic's memory is almost full with the stock firmware alone: about 6 KB is free, and SpecStik needs several times that. The first Basic builds tried to fit both. They did not start on real hardware (a white screen), so they were withdrawn.

The Basic build now works the way DipStick does on the NanoVNA: SpecStik is the whole on-screen interface.

- You get every SpecStik screen, in the same font as the Ultra.
- **Manual** (bottom left of the Home screen) lets you set the analyzer by hand: start and stop frequency, which jack, attenuation and RBW, with a marker.
- **Settings** has the colour theme, and Level Cal for both jacks, Self Test, Touch Cal, Touch Test, Frequency cal, update mode (DFU) and factory reset.
- The stock menus are not included. The waterfall, extra traces, presets, the special measurement modes and the deep expert tuning are not on the screen.
- PC control over USB stays.
- The stock firmware is one flash away, and you can switch back and forth as often as you like. Nothing on the tinySA is changed permanently.

**Use 0.4.0-pre or later on the Basic.** A tester has confirmed that it starts and runs on a real unit. The earlier Basic builds gave a white screen and were withdrawn ([issue #1](https://github.com/HamRadioDude/SpecStik/issues/1)).

## Install

The steps below are for the Ultra. The Basic has no SD card: use the USB (DFU) steps with the Basic file.

Your settings and calibration stay as they are.

**On Windows: the install kit (easiest, any model)**

The kit saves a full copy of your tinySA first, and installs only if that copy saved.

1. From the [releases page](https://github.com/HamRadioDude/SpecStik/releases), download `SpecStik-Windows-Kit.zip` and the `.bin` for your model (`SpecStik-Basic-` for the original tinySA, `SpecStik-Ultra-` for the Ultra or Ultra+).
2. Right-click the zip and choose Extract All. Put the `.bin` in the folder this makes, next to `install.bat`.
3. Double-click `install.bat`. Type 1 for the original tinySA or 2 for the Ultra.
4. Put the tinySA in update mode when it asks: switch it off, hold the jog switch in while you switch it on. The screen goes black or white. Plug it in and press any key.
5. The kit checks the model, saves a copy in the `backups` folder (named with the date and time), then installs. Wait for "Done".
6. Unplug, switch the tinySA off and on, then run Self Test from Settings > Calibrate.

If it stops, the window says why and what to do; nothing was written to the tinySA. If Windows cannot see the tinySA, install the WinUSB driver once with [Zadig](https://zadig.akeo.ie/): Options > List All Devices, pick STM32 BOOTLOADER, WinUSB, Install Driver.

To go back, double-click `restore.bat` and pick a copy. It puts the tinySA back exactly as it was, settings and calibration included.

The kit includes `dfu-util.exe` and `libusb-1.0.dll` from dfu-util 0.11, unchanged, with their licences (GPL v2 and LGPL 2.1). Their source is on the same release page.

**From the SD card**

1. Download `SpecStik-Ultra-<version>.bin` from the [releases page](https://github.com/HamRadioDude/SpecStik/releases).
2. Copy it to the top folder of the tinySA's SD card. You can do this on the tinySA itself with STORAGE > USB DISK; eject the drive on your computer when the copy is done.
3. Choose STORAGE > UPDATE FIRMWARE, pick the file and confirm.
4. Wait about 10 seconds while it restarts. Do not switch it off or pull the card during the update.

**Over USB (DFU)**

1. Put the tinySA in DFU mode: CONFIG > DFU, or hold the jog switch while switching it on.
2. Flash the file with dfu-util or any STM32 DFU tool:

       dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D SpecStik-Ultra-<version>.bin

## Go back to the stock firmware

On Windows with the install kit, run `restore.bat` and pick a copy from the `backups` folder. Otherwise, flash a stock tinySA `.bin` exactly the same way you installed SpecStik. Stock files are linked from [tinysa.org](https://tinysa.org).

**If the screen stays blank or the tinySA does not start:** hold the jog switch while switching it on. That starts DFU mode, which is built into the chip and cannot be erased by any firmware. Then flash a stock `.bin` over USB. Please also [report it](https://github.com/HamRadioDude/SpecStik/issues).

## Getting around

- Tap a button, or use the jog switch: up and down move between buttons, a press selects.
- **Back** is at the bottom left of every screen. A long press on the jog switch also goes back.
- **Themes:** Settings has four: Day (white with blue), Dark, Blue and CB safe (colour-blind safe: blue, yellow and magenta instead of green and red). Your choice is remembered.
- **Help:** tap the top bar of any screen (the **?**) for a short page about that screen. **Back** returns to where you were.
- **Calibration status:** the top bar says **Cal OK** when Level Cal has been done, and **No cal** in red when it has not. On the Basic, Cal OK is left out where the bar is full.
- **Battery:** the level is shown at the top right of every screen. The percentage is a rough figure worked out from the battery voltage, and it reads high while the tinySA is charging.

## Your own bands

The built-in bands are the amateur ones, plus a few others. If the bands you
watch are broadcast, commercial, ISM, pagers or something else, put them in a
file called **SPECSTIK.bnd** in the root of the microSD card, one band per line:

    start, end, level, "name"

Frequencies are in **Hz**, `level` is ignored (write `0`), and the name is up to
8 characters, which is what a row shows. Lines that do not start with a digit are
skipped, so comments and blank lines are fine. Up to 16 bands on the Ultra, 8 on
the Basic. For example:

    87500000, 108000000, 0, "FM"
    118000000, 137000000, 0, "Air"
    476425000, 477412500, 0, "UHF CB"

They appear as a group of their own, **My bands**, after Other radios. The group
is left out when there is no card or no file.

This is the same format the stock firmware's BANDS menu saves, so a `.bnd` file
from the stock firmware works if you rename it to `SPECSTIK.bnd`. The file is read
once, the first time you open a band list, so put the card in before you start.

Check your own country's allocations: they vary, and a band plan from somewhere
else will send you to the wrong place.

## The screens

### Check my radio

Shows your transmitter's power in watts and how clean its signal is.

1. **Radio power.** Pick the size of your radio, or the next size up.
2. **Attenuators.** The screen says how much attenuation you need in total (about 50 dB for 5 W, 65 dB for 100 W). Put a 30 dB attenuator on the tinySA and power attenuators rated for the radio's full power in front of it. Enter the total you fitted.
3. **Band,** in two taps: a group (**HF**, **VHF / UHF**, or **Other radios** for CB, Airband, MURS, Marine, PMR446, GMRS and UHF CB), then the band. For any other frequency, tap **Custom** and type it in MHz. Then **Start**, and key the radio on FM or CW so the carrier is steady.

What you see:

- **One answer across the top:** YOUR RADIO LOOKS CLEAN, CLOSE TO THE LIMIT or HARMONICS TOO STRONG.
- **Watts** in big digits. SpecStik finds the carrier on the band, then measures it again in a close-up, so a sweep point lands on its peak.
- **Each harmonic** (2nd to 5th) with PASS, CHECK or FAIL. CHECK means it misses the limit by 3 dB or less: add 10 dB of attenuation and measure again before blaming the radio.
- **A "Next:" line** under a CHECK or FAIL that says what to do. The reading is live, so it updates by itself while the radio is keyed.
- **"needs Ultra"** next to a harmonic (Ultra): it is above the normal range. Turn on **Ultra mode** in Settings to measure it; readings up there are less exact. **"out of range"** means it is above what the tinySA can measure at all.
- **A red screen** saying STOP TRANSMITTING means too much power is reaching the tinySA. Unkey at once and add attenuation.

The limits are the US FCC 97.307 rules for amateur radio. Above 225 MHz the US has no fixed number, so only the values are shown. In **Settings > Limits** you can switch to the European CEPT ERC/REC 74-01 limits: 43 + 10 log P dBc, at most 50 dB below 30 MHz and 70 dB above, with a verdict above 225 MHz too. On **Other radios** and **Custom** no limit is applied at all, since other services have other rules: you get the power and the harmonics in dBc, and judge them yourself. Check your own country's rules.

A red result is not always the radio's fault. Too much signal makes harmonics inside the tinySA itself, and an attenuator that is not the value printed on it throws the reading off.

The next time you open Check my radio it offers "Same setup as last time?", so a re-check takes two taps.

### Is it real?

A spectrum analyzer can show signals that are not really there. Pick a band (or **Custom**, then the start and stop of the part of the spectrum where the signal is), tap the signal, and tap **Is it real?** The tinySA runs three quick tests and answers:

- **REAL SIGNAL:** it comes in through the antenna jack.
- **OVERLOAD:** a strong signal is creating it inside the tinySA. Add an attenuator or a filter.
- **INSIDE THE tinySA:** the tinySA makes it itself. Ignore it.
- **IMAGE / SPUR:** it moved when the tinySA shifted its internal frequency, so it is not a real signal there.
- **NOT SURE:** the signal faded or comes and goes. Try again while it is on the air.

### Scan a band

Pick a ham band and see what is on it. Tap the graph to put a marker on a signal; **Peak** jumps to the strongest one. The frequency and level of the marker are shown at the top. The scale on the left is the level in dBm (10 dB per line), and the numbers under the graph are the start, middle and end frequency in MHz.

**Custom**, at the end of the band list, opens **Manual** for a range of your own, for example the aircraft band.

Bands above the normal range (800 MHz on the Ultra, 900 MHz on the Ultra+) need Ultra mode. SpecStik asks before turning it on, because readings up there are less exact and ghost signals are more likely.

### Test a receiver

A test signal for checking a receiver, set in S-units: S9 is -73 dBm below 30 MHz and -93 dBm above. Pick a band (or **Custom** and type the frequency), step the frequency with **<** and **>**, set the level with **-** and **+**, choose AM or FM with **Mod**, and turn the output on. Connect through a cable, not an antenna, and never transmit into the tinySA.

### Find noise

For hunting down interference. Pick a range, put the antenna on and walk around. The big number and the bar go up as you get closer to the source, the red mark holds the highest level seen, and "hotter" or "colder" tells you which way it is going. **Sound** adds a tone that rises with the signal.

The meter shows the strongest thing in the range, which in VHF is often an FM broadcast station and not the noise you are after. **Custom range** opens the same setup screen as Manual: type a start and stop frequency that leaves the station out (for example 109 to 300 MHz) and tap **Done**. A custom range uses the attenuation and RBW chosen there, and on the Ultra the built-in amplifier is not switched on for it.

### Manual

A range of your own, set by hand. Open it with **Custom** in the Scan a band list, or with **Manual** on the Basic's Home screen. The graph shows the range you chose; tap it to place a marker, or tap **Peak**. **Setup** opens:

- **Start** and **Stop:** tap one and type the frequency in MHz.
- **LOW jack / HIGH jack (Basic):** LOW covers 0.1 to 350 MHz and has the attenuator, HIGH covers 240 to 959 MHz.
- **Atten:** auto, or a fixed 0 to 30 dB (on the Basic, LOW jack only). More attenuation protects against overload from strong signals.
- **RBW:** auto, or a fixed filter width. Narrower separates close signals and lowers the noise, but sweeps slower.

On the Ultra the range stops at the top of the normal range unless Ultra mode is on.

### Settings

Everything about the tinySA itself, as a list. Each row shows its current value on the right; tap a row to change it or open it.

- **Theme:** each tap moves to the next one: Day, Dark, Blue, CB safe.
- **Brightness (Ultra):** each tap is 20% brighter, and after 100% it starts again at 20%.
- **Sound (Ultra):** the tone used by Find noise, on or off.
- **Limits:** the harmonic limits used by Check my radio: FCC (US, the default) or CEPT (Europe).
- **Ultra mode (Ultra):** measuring above the normal range (800 MHz on the Ultra, 900 MHz on the Ultra+). Turning it on shows what that means first; readings up there are less exact and ghost signals can show up. Check my radio needs it for harmonics above the normal range.
- **Calibrate:** shows OK or Not done, and opens the calibration screens below.
- **Update firmware:** shows the installed version, and opens update mode (DFU) for loading firmware over USB. On the Ultra you can also update from the SD card through Expert.
- **Factory reset:** back to factory settings, for when the trace is a flat line or the tinySA ignores changes. It erases all settings and your level calibration, so run Level Cal afterwards.

Changes are saved when you leave the screen with **Back**.

### Calibrate

- **Level Cal** (on the Basic: **Level Cal, LOW jack**): makes the dBm readings exact. Connect the short cable between the two jacks, tap Go and wait.
- **Self Test:** checks that the tinySA works, with the same cable. On the Basic each test shows PASS or FAIL.
- **Touch Cal:** for when taps land in the wrong place.
- **Level Cal, HIGH jack (Basic):** feed a steady signal of known level into the HIGH jack, tap **Set level** and type its real level in dBm.
- **Touch Test (Basic):** check where taps land.
- **Frequency cal (Basic):** puts a 10 MHz test signal on the calibration output. Measure it with a frequency counter you trust and type what you measured.

### Expert (Ultra)

The complete stock tinySA screens and menus. Choose **SPECSTIK** at the top of the stock menu to come back.

### About

Version, credits, and QR codes for Buy Me a Coffee and the Dude Tested YouTube channel.

## Something is wrong, or I have an idea

Please use [GitHub Issues](https://github.com/HamRadioDude/SpecStik/issues) for bug reports and feature requests. Say which model you have (Basic, Ultra or Ultra+), its hardware version (CONFIG > VERSION in the stock menus) and the SpecStik version (top right of the Home screen). A photo of the screen helps.

SpecStik is free software under the GNU GPL v3 or later and comes with no warranty.
