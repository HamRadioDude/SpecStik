# SpecStik user guide

SpecStik is firmware for the tinySA spectrum analyzer that puts the common ham radio jobs on big, plain buttons. This guide covers what it does, how to install it, how to use each screen, and how to go back to the stock firmware.

> **SpecStik is a pre-release and has not run on a real tinySA Ultra yet.** Treat every reading as unconfirmed until testers report back. There is no working build for the tinySA Basic yet; see [Which tinySA do I have, and what do I get?](#which-tinysa-do-i-have-and-what-do-i-get)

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

### tinySA Basic: SpecStik will take over the screen

The Basic's memory is almost full with the stock firmware alone: about 6 KB is free, and SpecStik needs several times that. The first Basic builds tried to fit both. They did not start on real hardware (a white screen), so they were withdrawn.

The reworked Basic build will work the way DipStick does on the NanoVNA: SpecStik becomes the whole on-screen interface.

- You will get every SpecStik screen, plus a plain **Manual** screen for setting start, stop, RBW and attenuation by hand.
- The stock menus will not be included. Features that only exist there, such as the waterfall and the special measurement modes, will not be on the screen.
- PC control over USB stays.
- The stock firmware is one flash away, and you can switch back and forth as often as you like. Nothing on the tinySA is changed permanently.

This guide will be updated when the Basic build has been tested on a real unit.

## Install (Ultra)

Your settings and calibration stay as they are.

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

Flash a stock tinySA `.bin` exactly the same way you installed SpecStik. Stock files are linked from [tinysa.org](https://tinysa.org).

**If the screen stays white or the tinySA does not start:** hold the jog switch while switching it on. That starts DFU mode, which is built into the chip and cannot be erased by any firmware. Then flash a stock `.bin` over USB. Please also [report it](https://github.com/HamRadioDude/SpecStik/issues).

## Getting around

- Tap a button, or use the jog switch: up and down move between buttons, a press selects.
- **Back** is at the bottom left of every screen. A long press on the jog switch also goes back.
- **Themes:** About > Theme switches between Day (white with blue), Dark and Blue. Your choice is remembered.

## The screens

### Check my radio

Shows your transmitter's power in watts and how clean its signal is.

1. **Radio power.** Pick the size of your radio, or the next size up.
2. **Attenuators.** The screen says how much attenuation you need in total (about 50 dB for 5 W, 65 dB for 100 W). Put a 30 dB attenuator on the tinySA and power attenuators rated for the radio's full power in front of it. Enter the total you fitted.
3. **Band,** then **Start**, then key the radio on FM or CW so the carrier is steady.

What you see:

- **One answer across the top:** YOUR RADIO LOOKS CLEAN, CLOSE TO THE LIMIT or HARMONICS TOO STRONG.
- **Watts** in big digits.
- **Each harmonic** (2nd to 5th) with PASS, CHECK or FAIL. CHECK means it misses the limit by 3 dB or less: add 10 dB of attenuation and measure again before blaming the radio.
- **A red screen** saying STOP TRANSMITTING means too much power is reaching the tinySA. Unkey at once and add attenuation.

The limits are the US FCC 97.307 rules. Above 225 MHz the US has no fixed number, so only the values are shown. Check your own country's rules.

A red result is not always the radio's fault. Too much signal makes harmonics inside the tinySA itself, and an attenuator that is not the value printed on it throws the reading off.

The next time you open Check my radio it offers "Same setup as last time?", so a re-check takes two taps.

### Is it real?

A spectrum analyzer can show signals that are not really there. Pick a band, tap the signal, and tap **Is it real?** The tinySA runs three quick tests and answers:

- **REAL SIGNAL:** it comes in through the antenna jack.
- **OVERLOAD:** a strong signal is creating it inside the tinySA. Add an attenuator or a filter.
- **INSIDE THE tinySA:** the tinySA makes it itself. Ignore it.
- **IMAGE / SPUR:** it moved when the tinySA shifted its internal frequency, so it is not a real signal there.
- **NOT SURE:** the signal faded or comes and goes. Try again while it is on the air.

### Scan a band

Pick a ham band and see what is on it. Tap the graph to put a marker on a signal; **Peak** jumps to the strongest one. The frequency and level of the marker are shown at the top.

Bands above the normal range (800 MHz on the Ultra, 900 MHz on the Ultra+) need Ultra mode. SpecStik asks before turning it on, because readings up there are less exact and ghost signals are more likely.

### Test a receiver

A test signal for checking a receiver, set in S-units: S9 is -73 dBm below 30 MHz and -93 dBm above. Pick a band, step the frequency with **<** and **>**, set the level with **-** and **+**, choose AM or FM with **Mod**, and turn the output on. Connect through a cable, not an antenna, and never transmit into the tinySA.

### Find noise

For hunting down interference. Pick a range, put the antenna on and walk around. The big number and the bar go up as you get closer to the source, the red mark holds the highest level seen, and "hotter" or "colder" tells you which way it is going. **Sound** adds a tone that rises with the signal.

### Fix / calibrate

- **Level Cal:** makes the dBm readings exact. Connect the short cable between the two jacks, tap Go and wait.
- **Self Test:** checks that the tinySA works, with the same cable.
- **Touch Cal:** for when taps land in the wrong place.
- **Fix my tinySA:** back to factory settings, for when the trace is a flat line or the tinySA ignores changes. It erases all settings and your level calibration, so run Level Cal afterwards.

### Expert (Ultra)

The complete stock tinySA screens and menus. Choose **SPECSTIK** at the top of the stock menu to come back.

### About

Version, credits, the colour theme, and QR codes for Buy Me a Coffee and the Dude Tested YouTube channel.

## Something is wrong, or I have an idea

Please use [GitHub Issues](https://github.com/HamRadioDude/SpecStik/issues) for bug reports and feature requests. Say which model you have (Basic, Ultra or Ultra+), its hardware version (CONFIG > VERSION in the stock menus) and the SpecStik version (top right of the Home screen). A photo of the screen helps.

SpecStik is free software under the GNU GPL v3 or later and comes with no warranty.
