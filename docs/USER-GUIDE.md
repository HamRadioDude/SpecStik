# SpecStik user guide

The same text as the [user manual](SpecStik-User-Manual.pdf) (PDF), for reading on GitHub.

So easy a "Ham Radio Dude" could do it · by Dude Tested · Dec 24, 2026

Version 0.8.5-test · Free to share

## What SpecStik is

SpecStik is free firmware for the tinySA spectrum analyzer. It puts the common radio jobs in one plain list on the Home screen and walks you through each one a step at a time.

| Home screen row | What it does |
| --- | --- |
| Check my radio | Measures your transmitter’s power and its harmonics, and gives a plain PASS, CHECK or FAIL |
| Is it real? | Tells you whether a signal on the screen is really on the air or made inside the tinySA |
| Scan a band | Shows what is on a band, or on any range you type in |
| Test a receiver | Sends a test signal of a known strength, set in S-units or typed in dBm |
| Find noise | A big hotter / colder meter for walking toward a source of interference |
| Manual | A range of your own, with the attenuation and filter set by hand |
| Calibrate | Level Cal, Self Test and Touch Cal |
| Settings | Colours, which way up the screen is, limits, firmware update, reset |
| Expert (Ultra only) | Opens the complete stock tinySA screens and menus |

![The SpecStik Home screen on the Ultra and on the original tinySA](screenshots/manual/01-home.png)

The Home screen on the Ultra (left) and on the original tinySA (right).

SpecStik is built on the original tinySA firmware by Erik Kaashoek and uses the same measuring code. What changes is how you get to it. Its screens and fonts follow DipStick, the matching firmware for the NanoVNA.

**SpecStik is a test build.** Testers have run it on the original tinySA and on the Ultra ZS405, Ultra+ ZS406 and Ultra+ ZS407, and compared its readings with calibrated analyzers: most were within about 1 dB. That is a small number of units, so treat PASS, CHECK and FAIL as a guide and check anything that matters a second way. The pictures in this manual come from a PC simulator that runs the real screen code; they are not photos of a tinySA.

Nothing here is permanent. The stock firmware is one install away, and you can switch back and forth as often as you like.

## The one safety rule

**Never connect a radio directly to the tinySA.**

The tinySA measures tiny signals. Its input can be damaged by anything much stronger than a hundredth of a watt, and even a 5 watt handheld puts out 500 times that. A transmitter wired straight in destroys the input in an instant.

To measure a transmitter you put attenuators between the radio and the tinySA. An attenuator is a small in-line part that soaks up most of the power and lets a known, tiny fraction through.

1. Put a **30 dB attenuator** on the tinySA's jack first, and leave it there.
2. Add **power attenuators rated for your radio's full transmit power** between that and the radio. The power rating matters: a 2 watt attenuator on a 100 watt radio burns out.
3. Let SpecStik tell you the total. **Check my radio** asks for your radio's power and shows how much attenuation you need. SpecStik calls attenuators “pads” on its screens.

| Radio power | Total attenuation |
| --- | --- |
| 5 W | 50 dB |
| 10 W | 55 dB |
| 50 W | 60 dB |
| 100 W | 65 dB |

If the screen ever turns red while you transmit, stop transmitting and add attenuation.

Receiving is different. An antenna on the tinySA for scanning a band or hunting noise is fine, as long as you are not transmitting nearby on another radio at high power.

## Which tinySA do I have?

There are two families, and each has its own SpecStik file. Installing the wrong file does no harm, but it will not start; install the right one and carry on.

|  | Original tinySA (“Basic”) | tinySA Ultra and Ultra+ |
| --- | --- | --- |
| Screen | 2.8 inch | 4 inch |
| Jacks | Two: LOW and HIGH | RF on the left, CAL on the right |
| Models | tinySA | ZS405, ZS406, ZS407 |
| SD card slot | No | Yes |
| File to use | `SpecStik-Basic-<version>.bin` | `SpecStik-Ultra-<version>.bin` |
| Tried by testers | Yes, hardware v0.3 | Yes: ZS405, ZS406 and ZS407 |

### What each one gets

**Ultra and Ultra+: SpecStik is added on top.** The complete stock firmware is still there. Open **Expert** on the Home screen for the stock screens and menus, and choose **SPECSTIK** at the top of the stock menu to come back.

**Original tinySA: SpecStik takes the place of the stock menus.** Its memory holds 118,784 bytes of firmware. The stock firmware alone is about 113,000 and SpecStik’s screens are about 33,000, so the two together do not fit. To make up for it, Manual and Calibrate do more on this model, and the Windows kit’s `stock.bat` switches to the stock firmware and back in a couple of minutes, with calibration kept. The waterfall, extra traces, presets and the deep expert tuning are not on SpecStik’s screens. Control from a PC over USB still works.

|  | Original tinySA | Ultra and Ultra+ |
| --- | --- | --- |
| All the SpecStik jobs | Yes | Yes |
| Manual (a range of your own) | Yes, both jacks | Yes |
| Stock screens and menus | No; switch with `stock.bat` | Yes, under Expert |
| Harmonics checked | 2nd and 3rd | 2nd to 5th |
| Sound in Find noise | No | Yes |
| Brightness control | No | Yes |
| Highest band | 33 cm (902 to 928 MHz) | 13 cm (2.3 to 2.45 GHz) |

Genuine units only for now. Clones have not been tried, and some fail even the stock self test.

## Install

Everything is on the releases page: [github.com/HamRadioDude/SpecStik/releases](https://github.com/HamRadioDude/SpecStik/releases)

Your settings and calibration stay as they are. Each release lists a SHA-256 checksum for its files, so you can confirm a download is intact before you use it.

### Windows: the install kit (easiest)

On a Windows computer, the install kit does the whole job for any model. It is one zip, `SpecStik-<version>-Windows-kit.zip`, with SpecStik for both models inside. It saves a full copy of your tinySA first, and puts SpecStik on only if that copy saved. The copy keeps your settings and calibration, so you can always go back.

You need: the tinySA, charged; a USB cable that carries data (some cables only charge); about 15 minutes the first time. On the original tinySA it can take much longer: leave the cable in until the window says it is done.

1. Download the kit zip from the releases page.
2. Right-click the zip and choose Extract All. The kit does not work from inside the zip.
3. Double-click `install.bat`. If Windows warns that the file came from the internet, choose More info, then Run anyway. Type 1 for the original tinySA or 2 for the Ultra or Ultra+.
4. Step 1 of 3: put the tinySA in update mode and plug it in, as the window shows. Switch it off, hold the jog switch in while you switch it on, and let go after a second. The screen goes black or white. Then press any key.
5. Step 2 of 3: the kit finds the tinySA, checks it is the model you picked, and saves a copy of it in the `backups` folder. Each copy is named with the model, the date and the time.
6. Step 3 of 3: it puts SpecStik on. Wait for “Done. SpecStik is on your tinySA.”
7. Unplug the USB cable and switch the tinySA off and on again. Then open Calibrate on the Home screen and run Self Test. If the top bar shows NO CAL, run Level Cal too.

#### If Windows Defender flags the kit

Windows Defender has flagged a SpecStik kit as `Trojan:Script/Wacatac.B!ml`. That is a false alarm. The `!ml` means Defender’s machine-learning check guessed, which often happens with new zips that contain scripts. The kit holds only plain-text `.bat` scripts you can read in Notepad, the firmware files, and `dfu-util.exe` and `libusb-1.0.dll` exactly as the dfu-util project ships them. Check the zip against the SHA-256 on the release page. If Defender blocks it, please report it in [issue #18](https://github.com/HamRadioDude/SpecStik/issues/18) and do not turn Defender off to get round it. You can install the `.bin` file with any DFU tool instead.

#### When the kit stops

The kit stops with a message starting STOPPED at the first problem, and says what to do. In every case below, nothing was written to the tinySA.

| The window says | What to do |
| --- | --- |
| dfu-util.exe is not in this folder | Extract the zip with Extract All and run `install.bat` from the folder that makes. |
| no file of SpecStik for the tinySA is in this folder | The `.bin` files were moved or deleted. Extract the zip again. |
| too big, or much too small | That `.bin` is for the other model, or not a tinySA file. Extract the zip again. |
| this computer cannot see the tinySA in update mode | Check the screen is black or white, then try another USB port and cable. The first time, Windows may need the Zadig driver (below). |
| does not look like a (model) | You picked the other model at the start. Run `install.bat` again and pick the other number. |
| the copy of your tinySA could not be saved | SpecStik was not put on. Check the model you picked, put the tinySA in update mode again, and run `install.bat` again. |

If it stops while putting SpecStik on, the tinySA is not damaged. Put it in update mode again and run `install.bat` again, or run `restore.bat` to put back the copy saved a moment before.

#### The Zadig driver (once per computer)

If Windows cannot see the tinySA in update mode, it needs a different driver. This is common and only needs doing once.

1. Download Zadig from [zadig.akeo.ie](https://zadig.akeo.ie/) and run it.
2. Click **Options**, then **List All Devices**.
3. Pick **STM32 BOOTLOADER** from the list.
4. Make sure the box to the right of the green arrow says **WinUSB**.
5. Click **Install Driver** or **Replace Driver**, and wait for it to finish. Then run `install.bat` again.

#### Going back with restore.bat

Double-click `restore.bat`. It lists the copies in the `backups` folder by number. Type the number of the one you want and confirm with Y, then put the tinySA in update mode when asked. It puts the tinySA back exactly as it was when that copy was saved, settings and calibration included. It reads the model from the copy’s size and refuses a copy that does not match the tinySA plugged in.

Keep the `backups` folder somewhere safe.

#### Switching to the stock firmware with stock.bat

Double-click `stock.bat` to put the stock tinySA firmware on, with all its menus. It works just like `install.bat`: it saves a copy first, and your calibration and settings are kept. Run `install.bat` to come back to SpecStik. You can switch as often as you like.

It is also a quick check when something looks wrong: if the stock firmware shows the same problem, it is the tinySA or the setup, not SpecStik.

The stock firmware in the kit is version 1.4-345, built unchanged from Erik Kaashoek’s source. It is the version SpecStik is based on. For the newest stock firmware, see tinysa.org.

#### What is in the kit

`install.bat`, `restore.bat`, `stock.bat` and a `README.txt` with the same steps; SpecStik and the stock firmware for both models; and `dfu-util.exe` and `libusb-1.0.dll` from dfu-util 0.11, a free program by other people that talks to the tinySA in update mode. Those two are included unchanged, with their licence files next to them: dfu-util under the GNU GPL version 2, libusb under the GNU LGPL version 2.1. Their source code is on the 0.8.0-test release page.

Testers have installed with the kit on Windows, but not on every setup, and stock.bat is newer and less tried. If one stops with a message that does not help, please report it.

### Ultra and Ultra+: from the SD card

This needs no computer software.

1. Copy `SpecStik-Ultra-<version>.bin` to the top folder of the tinySA’s SD card. You can do this on the tinySA itself with STORAGE > USB DISK in the stock menu; eject the drive on your computer when the copy is done.
2. In the stock menu choose STORAGE > UPDATE FIRMWARE, pick the file and confirm. If SpecStik is already installed, open Expert on the Home screen first to reach the stock menu.
3. Wait about 10 seconds while it restarts. Do not switch it off or pull the card during the update.

One version to avoid here: on 0.8.3-test, an SD card update from SpecStik to any other firmware stops near the end with a red bar. The tinySA is not harmed, and update mode recovers it. Leave 0.8.3-test with the kit or a DFU tool instead. 0.8.4-test and later are fine.

### Any model: over USB (DFU)

The original tinySA has no SD card, so it is updated over USB. The Windows kit does these steps for you; do them by hand on a Mac or Linux computer.

1. Put the tinySA in update mode (DFU). With SpecStik installed: Settings > Firmware > Enter DFU. With the stock firmware: CONFIG > DFU. On any firmware: hold the jog switch in while switching the tinySA on. The screen goes black or white, depending on the model; that is normal.
2. Connect the USB cable to your computer.
3. Install the file with dfu-util or any STM32 DFU tool:

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D SpecStik-Ultra-<version>.bin
```

The tinySA restarts into SpecStik.

### After installing

1. Check the version in the top bar of the Home screen.
2. Run Calibrate > Self Test with the short cable between the two jacks.
3. If you have never calibrated this tinySA, run Level Cal as well.

## Getting around

Every screen is built the same way, so once you know one you know them all.

- **Top bar:** the DT mark, the name of the screen, and a **?** for Help. On the right: the calibration status and the battery level, and sometimes one more box such as the band.
- **Middle:** the job itself, as a list, big buttons or a live reading.
- **Bottom row:** up to four keys. **Back** is always at the far right, and the main action is the coloured key next to it.

### Lists

Home, the band lists, Calibrate and Settings are lists. Tap a row to open it. Or move the highlight with the down and up keys and tap **Open**. A row shows its current value, or a short hint, on the right.

### Touch or jog switch

- **Touch:** tap any row, button or key.
- **Jog switch:** push it up or down to move the highlight, and press it to select. The highlight stops at the top and bottom of a list. A long press goes back.

### DT: straight back to Home

Tap the **DT** mark at the top left of any screen to go straight to the Home screen. Many screens also have a **Menu** key that does the same. Either way SpecStik first turns the test signal off, so nothing is left transmitting.

### Help

Tap the **?** in the top bar for a short page about the screen you are on. **Back** returns you to where you were, with nothing lost.

![The Help page for Check my radio, and Settings on the original tinySA](screenshots/manual/02-help-settings.png)

Help for Check my radio on the Ultra (left), and the Settings list on the original tinySA (right).

### Which way up: the Screen setting

SpecStik is held upright, like a phone, with the jacks at the top. **Settings > Screen** changes that, and the choice is remembered:

| Screen | How you hold the tinySA |
| --- | --- |
| Portrait | Upright, jacks at the top. The default |
| Flipped | Upright, jacks at the bottom |
| Landscape | Sideways, as with the stock firmware |

![The Home screen in Portrait and in Landscape](screenshots/manual/04-screen.png)

The same Home screen in Portrait and in Landscape.

A few screens are always sideways, whatever you choose: Check my radio (to fit the harmonics table), Level Cal, Self Test, Touch Cal, and the stock screens under Expert.

### Calibration status

The top bar says **CAL OK** when Level Cal has been done. It says **NO CAL** in a warning colour when it has not, and then the dBm and watts readings cannot be trusted: run Calibrate > Level Cal.

### Battery

The battery percentage is at the top right of every screen, and turns red below 15%. It is a rough figure worked out from the battery voltage, and it reads high while the tinySA is charging.

### Colour themes

Settings > Theme has five, the same five as DipStick. Each tap moves to the next one, and your choice is remembered.

| Theme | Look |
| --- | --- |
| Day | White with blue. The default, and the easiest to read in daylight |
| DT | Black with yellow |
| Night | Black with red, easy on the eyes in the dark |
| CB safe | Colour-blind safe: black with orange, and it does not rely on telling red from green |
| Phosphor | Green on black |

![The five colour themes](screenshots/manual/03-themes.png)

Day, DT, Night, CB safe and Phosphor.

In every theme a result is also written out in words, so colour is never the only clue.

## Check my radio

Shows your transmitter’s power in watts and how clean its signal is. This is the job SpecStik was made for. Its screens are always sideways, to fit the harmonics table.

You need: the radio, a 30 dB attenuator, power attenuators rated for the radio’s full power, and cables to join them.

### Step by step

1. Open **Check my radio**.
2. **Power.** Pick the size of your radio. If yours is in between, pick the next size up.
3. **Pads.** The screen shows how much attenuation you need in total. Fit the attenuators, with the 30 dB one on the tinySA, and enter the total you fitted with the -10, -1, +1 and +10 buttons. Or tap the number and type it, in half-dB steps: a pad that measures 50.5 dB can be entered as 50.5. If the total is too low for the power you picked, the screen says “Too little!” in red.
4. **Band.** Pick a group (HF, VHF / UHF, or Other radios for CB, Airband, MURS, Marine, PMR446, GMRS and UHF CB), then the band you will transmit on. For any other frequency, pick Custom and type it in MHz.
5. **Connect.** The Ready screen repeats your setup and names the jack: RF on the Ultra; on the original tinySA, LOW up to 350 MHz and HIGH above that, with an arrow pointing to it.
6. Tap **Start**, then key the radio. Use FM or CW so the carrier is steady. Keep it keyed for a few seconds until the reading settles, then unkey.

![Check my radio: power, pads and the Ready screen](screenshots/manual/05-check-steps.png)

Pick the power, enter the pads you fitted, then connect and start.

The next time you open Check my radio it asks “Same setup as last time?”, so a re-check takes two taps.

### Reading the result

One answer runs across the top of the screen:

| Top line | Meaning |
| --- | --- |
| YOUR RADIO LOOKS CLEAN | Every harmonic is inside the limit |
| CLOSE TO THE LIMIT | At least one harmonic misses by 3 dB or less |
| HARMONICS TOO STRONG | At least one harmonic is over the limit by more than 3 dB |
| CLEAN BY THE GUIDE, CLOSE TO THE GUIDE, ABOVE THE GUIDE | The same three answers, where the international guide is used and not a fixed rule (see The limits) |
| CLEAN, AS FAR AS I CAN SEE | What could be measured is inside the limit, but at least one harmonic could not be judged |
| CAN’T SEE THE HARMONICS | None of the harmonics stands out of the noise. Try 10 dB less attenuation |
| POWER MEASURED | The power is good, but every harmonic is out of the tinySA’s range |

![Check my radio results: clean, too strong, and stop transmitting](screenshots/manual/06-check-results.png)

A clean radio, a radio with a harmonic that is too strong, and the red warning that too much power is reaching the tinySA.

Below it are the power in watts, in big digits, the level in dBm and the frequency, and one line per harmonic. A harmonic is a weaker copy of your signal at two, three, four or five times its frequency. The Ultra checks the 2nd to 5th; the original tinySA checks the 2nd and 3rd. The number is in dBc: how many dB the harmonic is below your carrier.

| Verdict | Meaning | What to do |
| --- | --- | --- |
| PASS | Inside the limit | Nothing |
| CHECK | Misses by 3 dB or less | Add 10 dB of attenuation and measure again before blaming the radio |
| FAIL | Over the limit by more than 3 dB | Measure again with more attenuation. If it still fails, the radio needs a filter or a repair |

Under a CHECK or FAIL, a line starting with Next: says what to do. The reading is live: it keeps updating for as long as the radio is keyed.

### When a harmonic is too weak to see

A spectrum analyzer cannot prove a harmonic is absent, only that it is below its own noise. From 0.8.5-test, a harmonic gets a number only when it stands out of the noise next to it. Otherwise its line says one of these:

| The line says | Meaning |
| --- | --- |
| under -64 (with PASS) | Nothing was seen. Whatever is there is weaker than -64 dBc, and that is already inside the limit, so it is a true pass |
| can’t see it | Nothing was seen, and the noise is not low enough to say it passes. No verdict. Take out 10 dB of attenuation and look again |
| needs Ultra (Ultra) | The harmonic is above the normal range. Turn on Ultra mode in Settings to measure it; readings up there are less exact |
| out of range | It is above anything the tinySA can measure |
| measuring... | Not reached yet. Keep the radio keyed |

Near the edge of the noise a line can switch between a number and “under” from one sweep to the next. Both are honest, and the PASS does not change.

![Check my radio: harmonics lost in the noise, none seen, and a carrier too weak](screenshots/manual/07-check-noise.png)

Harmonics lost in the noise, none seen at all, and a carrier that is too weak.

### When it will not start measuring

| The screen says | Meaning | What to do |
| --- | --- | --- |
| No signal seen on this band yet. | Nothing stands out on the band | Key the radio. Check the cable, the band and the jack |
| Seeing -67 dBm. This needs -60 dBm. | Your signal is there, but too weak at the tinySA to measure | Take out some attenuation, or use more power. The number shows how far off you are |
| STOP TRANSMITTING, on a red screen | Too much power is reaching the tinySA | Unkey at once and add attenuation |

### How the attenuation is handled

The pads you entered are added back to every reading, so the watts are your radio’s and not what reaches the tinySA. The tinySA’s own built-in attenuator is set for you, to keep its input at a comfortable level. If the screen says “Strong at the input”, add 10 dB of pads for cleaner harmonic readings.

### The limits

On the ham bands SpecStik uses the US amateur rules, FCC 97.307, unless you change **Settings > Limits**. Check your own country’s rules.

| Where | Harmonics must be at least |
| --- | --- |
| Ham bands below 30 MHz (FCC) | 43 dB below the carrier |
| Ham bands 30 to 225 MHz (FCC) | 60 dB below the carrier, or 40 dB for 25 W or less |
| Ham bands above 225 MHz (FCC) | No fixed US number, so the international guide is used |
| Other radios and Custom | The international guide, since not every user is a ham |
| Limits set to CEPT | 43 + 10 log P dB below the carrier (P in watts): at most 50 dB below 30 MHz and 70 dB above |

The international guide is 43 + 10 log P dB below the carrier, at most 70 dB. It is the same formula as CEPT ERC/REC 74-01 and ITU-R SM.329. For a 5 W radio it comes to 50 dB. When the guide is used the top line says GUIDE and not LIMIT, and a note under the results says so, because a guide is not the rule for your radio service.

### Before you blame the radio

- Too much signal makes harmonics inside the tinySA itself. That is why CHECK and FAIL ask you to add attenuation and try again. A real harmonic stays the same number of dB below the carrier; a false one drops away.
- Attenuators are not always the value printed on them. A wrong value throws the watts reading off, though not the harmonic verdicts. If you have measured yours, type the real value.
- One tester’s ZS406 read about 2 dB low on power. If the watts look wrong, run Level Cal and compare with a power meter if you can.

## Is it real?

A spectrum analyzer can show signals that are not really there. Some are made inside the analyzer when a strong signal overloads it, and some are by-products of how it tunes. This job tells you which kind you are looking at.

### Step by step

1. Open **Is it real?** and pick a group, then the band. Or pick Custom, type the start and stop of the part of the spectrum where the signal is, and tap Done.
2. Tap the signal on the graph. A marker line jumps to it, and its frequency and level show at the top. **Peak** puts the marker on the strongest signal for you.
3. Tap **Is it real?** in the bottom row.
4. Wait while the tinySA runs three quick tests. Keep the signal on the air while it works. **Again** repeats the test.

![Is it real?: a range, the graph and an answer](screenshots/manual/08-is-it-real.png)

A range of your own, the graph with a marker, and an answer.

### The answers

| Answer | Meaning | What to do |
| --- | --- | --- |
| REAL SIGNAL | It comes in through the antenna jack | Trust it |
| OVERLOAD | A strong signal is creating it inside the tinySA | Add an attenuator or a filter and look again |
| INSIDE THE tinySA | The tinySA makes it itself | Ignore it |
| IMAGE / SPUR | It moved when the tinySA shifted its internal frequency, so it is not a real signal at that spot | Ignore it |
| NOT SURE | The signal faded or comes and goes | Try again while it is on the air |

## Scan a band

Pick a band and see what is on it.

### Step by step

1. Open **Scan a band** and pick a group: HF, VHF / UHF, or Other radios. Then pick the band.
2. Read the graph. Left to right is frequency, and up is stronger.
3. Tap a signal to put a marker on it, or tap **Peak** for the strongest one. The marker’s frequency and level show in big type at the top.
4. **Is it real?** tests the marked signal. **Menu** goes Home, and **Back** returns to the band list.

![The band groups, a band list and the Scan a band graph](screenshots/manual/09-scan.png)

The groups, the bands in one group, and the 2 m band with a marker on the strongest signal.

### Reading the graph

- **The scale on the left** is the level in dBm, with a line every 10 dB. Every 10 dB down is ten times weaker.
- **The numbers underneath** are the start, middle and end of the range in MHz.
- **The ragged floor** along the bottom is noise. A signal is anything that stands clearly above it.
- The graph picks its own top from the strongest signal and shows 80 dB below that.

The tinySA sweeps across the band, which takes a moment. A short transmission can fall between sweeps, so it shows steady signals well and brief ones poorly.

On the Ultra, bands above the normal range need Ultra mode. SpecStik asks before turning it on, because readings up there are less exact and false signals are more likely.

### Custom and Manual: a range of your own

**Custom**, in the list of groups, asks for a start and a stop frequency and then shows that range, for example the aircraft band from 118 to 137 MHz. **Manual** on the Home screen opens the same graph and setup.

On the graph, **Setup** opens the settings for the range:

1. Tap Start, type the frequency in MHz on the keypad and tap OK. Do the same for Stop.
2. Leave Atten and RBW on auto unless you have a reason to change them.
3. Tap **Done**.

![Manual, its setup and the keypad](screenshots/manual/10-manual.png)

The Manual graph, its setup on the Ultra, and the keypad for typing a frequency.

| Setting | What it does |
| --- | --- |
| LOW jack / HIGH jack (original tinySA) | LOW covers 0.1 to 350 MHz and has the attenuator. HIGH covers 240 to 959 MHz |
| Atten | Auto, or a fixed 0 to 30 dB. More attenuation protects against overload from strong signals. On the original tinySA, LOW jack only |
| RBW | Auto, or a fixed filter width. Narrower separates close signals and lowers the noise, but sweeps slower |

On the Ultra the range stops at the top of the normal range unless Ultra mode is on.

## Test a receiver

Turns the tinySA into a signal generator: a steady test signal of a known strength, for checking that a receiver hears what it should.

Connect with a cable, through the receiver’s antenna jack. The signal comes out of the **RF** jack on the Ultra (not CAL), and out of the **LOW** jack on the original tinySA. Never transmit into the tinySA. If the radio is a transceiver, make sure it cannot key up: turn the power down and unplug the microphone or key.

### Step by step

1. Open **Test a receiver** and pick the band, or Custom and type the frequency.
2. Step the frequency with < and > until it matches the receiver. The **Step** key changes the step size: 1 kHz, 10 kHz, 100 kHz or 1 MHz.
3. Set the level with - and +, one S-unit at a time. Or tap the level itself and type it in dBm, for example -47.5.
4. Choose AM or FM with the **Mod** key, or leave it as a plain carrier.
5. Tap **Turn ON**. Turn it off when you are done. Leaving the screen turns it off too.

![Test a receiver, typing a level, and the lowest level](screenshots/manual/11-receiver.png)

The signal generator, typing a level, and the lowest level it can send.

### The lowest level

The tinySA cannot send a signal weaker than about -115 dBm. The - key stops there, at S6 on VHF and UHF, and the screen says “Lowest level it can send. For weaker, add a pad.” A 20 dB attenuator on the cable takes every level 20 dB lower: S6 becomes about S3.

### What the S-units mean

|  | Below 30 MHz | Above 30 MHz |
| --- | --- | --- |
| S9 | -73 dBm | -93 dBm |
| Each S-unit down | 6 dB weaker | 6 dB weaker |

If the receiver's S-meter reads close to what SpecStik is sending, the receiver's front end is healthy. Many S-meters are only roughly calibrated, so a difference of an S-unit or two is normal.

## Find noise

For hunting down interference: a noisy power supply, a plasma TV, a bad insulator on a power pole.

### Step by step

1. Put an antenna on the tinySA. A short whip is fine, and a small loop is better for pointing.
2. Open **Find noise** and pick the range where you hear the noise: HF (1 to 30 MHz), VHF (30 to 300 MHz), UHF (300 to 800 MHz), or Custom for a range of your own.
3. Walk around and watch the screen.

![Find noise: the ranges and the meter](screenshots/manual/12-noise.png)

The ranges, and the noise meter: the big number, the bar, and the mark for the highest level seen.

### Reading the screen

- The big number and the bar rise as you get closer to the source.
- The mark on the bar, and “max” under it, hold the highest level seen so far. **Reset max** clears it.
- “hotter” or “colder” tells you which way the level is going.
- The graph underneath shows the whole range, so you can see what the meter is reading.
- **Sound** (Ultra) adds a tone that rises in pitch with the signal, so you can keep your eyes on where you are walking.

Turn the antenna as you go. The reading drops when the antenna points away from the source, which gives you a direction. When the level is high everywhere, move the antenna closer to each suspect in turn, or unplug things one at a time and watch for the drop.

On the Ultra the built-in amplifier is switched on for this job, so it picks up weaker noise.

### When a strong station drowns out the noise

The meter shows the strongest thing in the range. In VHF that is often an FM broadcast station (88 to 108 MHz) and not the noise you are after. **Custom** fixes that: it opens the same setup screen as Manual, where you type a start and stop frequency that leaves the station out, for example 30 to 87 MHz or 109 to 300 MHz. Tap **Done** and the meter runs on your range.

A custom range uses the attenuation and RBW chosen on that screen. On the Ultra the built-in amplifier is not switched on for a custom range.

## Settings

Everything about the tinySA itself, as a list. Each row shows its current value on the right. Tap a row to change it or to open it. Your choices are remembered.

| Row | Shows | A tap |
| --- | --- | --- |
| Theme | Day, DT, Night, CB safe or Phosphor | Moves to the next theme |
| Screen | Portrait, Flipped or Landscape | Turns the screen to the next one |
| Brightness (Ultra) | The level in percent | Goes 20% brighter; after 100% it starts again at 20% |
| Sound (Ultra) | On or Off | Switches the tone used by Find noise |
| Ultra mode (Ultra) | On or Off | Measuring above the normal range. Turning it on explains it first: readings are less exact up there, and ghost signals can show up |
| Limits | FCC or CEPT | Switches the harmonic limits used by Check my radio |
| Firmware | The installed version | Opens update mode (DFU) for loading firmware over USB |
| Factory reset |  | Opens the factory reset screen |
| About |  | Version, credits and two QR codes |

![Settings and Calibrate](screenshots/manual/13-settings.png)

Settings and Calibrate on the Ultra, and Calibrate on the original tinySA, which has three more rows.

### Calibrate

Calibrate is its own row on the Home screen, and shows OK when Level Cal has been done. All of these use the short cable that came with the tinySA, connected between its two jacks, unless the step says otherwise.

| Row | When to use it | How |
| --- | --- | --- |
| Level Cal (original tinySA: Level Cal, LOW jack) | Once on a new tinySA, and after a factory reset. Makes the dBm readings exact | Connect the cable, tap Go, wait about a minute, touch the screen when it says so |
| Self Test | Whenever something looks wrong, and after installing | Connect the cable, tap Go, wait about a minute |
| Touch Cal | When taps land in the wrong place | Lift your finger, then tap each cross as it appears |
| Level Cal, HIGH jack (original tinySA) | For exact readings on the HIGH jack | Feed in a steady signal of known level, tap Set level and type its real level in dBm |
| Touch Test (original tinySA) | To check where taps land | Draw on the screen |
| Frequency cal (original tinySA) | For exact frequency readings | Measure the 10 MHz test signal with a frequency counter you trust, tap Enter and type what you measured |

On the original tinySA, Self Test lists each test with PASS or FAIL as it runs, and says “Self Test finished” when it is done. One failed test does not always mean a broken tinySA: check the cable is the short one, pushed fully home on both jacks, and run it again.

### Factory reset

Use this when the trace is a flat line or the tinySA ignores changes. It erases all settings, presets and your level calibration, then restarts. Run **Level Cal** afterwards. The button asks you to confirm before it does anything.

## Expert and About

**Expert** (Ultra) opens the complete stock tinySA screens and menus: the waterfall, extra traces, presets, markers, the special measurement modes and everything else the original firmware offers. Nothing has been removed. Because it is easy to tap by mistake, it asks first: “Open the stock tinySA screens?” Tap **Open** to go on, or **Back**. To come back to SpecStik, open the stock main menu and choose **SPECSTIK** at the top.

The original tinySA has no Expert row. Use `stock.bat` in the Windows kit to switch to the stock firmware.

**About**, at the end of Settings, shows the version, the credits, and two QR codes: one for Buy Me a Coffee and one for the Dude Tested channel on YouTube. Quote the version when you report a problem.

![The Expert question and the About screen](screenshots/manual/14-expert-about.png)

The question before the stock screens open, and the About screen.

## Go back to the stock firmware

You can switch between stock and SpecStik as often as you like. Your calibration is kept either way.

| Way | What it does |
| --- | --- |
| `stock.bat` in the Windows kit | Puts stock firmware 1.4-345 on, after saving a copy of the tinySA. `install.bat` brings SpecStik back |
| `restore.bat` in the Windows kit | Puts back exactly what was on the tinySA when the kit saved a copy, settings and calibration included |
| Ultra: the SD card | Expert > STORAGE > UPDATE FIRMWARE with a stock `.bin` on the card. Not from 0.8.3-test (see Install) |
| Any model, any computer | Install a stock `.bin` over USB (DFU), the same way as SpecStik. Stock files are linked from tinysa.org |

If the screen stays white or the tinySA does not start: hold the jog switch in while switching it on. That starts update mode (DFU), which is built into the chip and cannot be erased by any firmware. Then install a `.bin` over USB. The tinySA is not harmed.

## Something is wrong

| What you see | Try this |
| --- | --- |
| White screen after installing, nothing else | Wrong file for the model, or the install did not finish. Hold the jog switch in while switching on, then install again over USB |
| The screen is upside down or sideways | Settings > Screen. Check my radio is always sideways |
| I opened the stock screens by mistake | Open the stock main menu and choose SPECSTIK at the top |
| The screen turns red while transmitting | Too much power is reaching the tinySA. Unkey at once and add attenuation |
| Check my radio says “No signal seen” | Key the radio, and check the cable, the band and the jack |
| Check my radio says “Seeing ... This needs -60 dBm” | The signal is too weak at the tinySA. Take out some attenuation |
| A harmonic says “can’t see it” | It is lost in the noise. Take out 10 dB of attenuation and look again |
| The watts reading is far off | Check the total attenuation you entered matches what is fitted. Run Level Cal |
| CHECK or FAIL on a radio you trust | Add 10 dB of attenuation and measure again. Too much signal makes false harmonics inside the tinySA |
| Test a receiver will not go lower | The tinySA cannot send less than about -115 dBm. Add a pad on the cable |
| The trace is a flat line | Check the cable and the jack. If it stays flat, Settings > Factory reset, then Level Cal |
| Taps land in the wrong place | Calibrate > Touch Cal. The jog switch works meanwhile |
| A signal that should not be there | Run Is it real? on it |
| Self Test fails a test | Use the short cable, pushed fully home on both jacks, and run it again |
| Battery percentage looks wrong | It is a rough figure from the battery voltage, and reads high while charging |
| Windows Defender flags the kit | A false alarm. See Install |
| Not sure whether it is SpecStik or the tinySA | Run `stock.bat` and try the same thing on the stock firmware |

### Report a bug or share an idea

Bugs and ideas go to GitHub Issues: github.com/HamRadioDude/SpecStik/issues

Say which tinySA you have, its hardware version, the SpecStik version from the top of the Home screen, what you did, and what you saw. A photo of the screen helps. Reports that everything worked are just as useful, because every model still needs testers.

## Support the project

SpecStik is free. If it helps you, two things keep it going:

- **Buy me a coffee:** buymeacoffee.com/hamradiodude
- **Subscribe to Dude Tested on YouTube:** youtube.com/@DudeTested

Both QR codes are on the About screen, at the end of Settings.

### Credits and licence

SpecStik is based on the tinySA firmware by Erik Kaashoek, which builds on NanoVNA work by edy555 and DiSlord and on the ChibiOS real-time system. It is licensed under the GNU General Public License, version 3: you may use, share and change it, and anyone who passes it on must offer the source under the same licence. The source is at github.com/HamRadioDude/SpecStik.

The screens and fonts follow DipStick, at github.com/HamRadioDude/NanoVNA-DipStick. The screen fonts are Atkinson Hyperlegible, from the Braille Institute, and DejaVu Sans, each used under its own free licence.

Thank you to everyone who installed a test firmware on their own tinySA and wrote down exactly what happened, and to those who sent code and ideas. They are listed by GitHub username in [CONTRIBUTORS.md](../CONTRIBUTORS.md).
