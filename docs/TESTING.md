# Testing a new SpecStik release

A simple list to work through each time a new test release comes out. You don't need to be an expert, and you don't need to do all of it. Do the parts you can and tell us what you saw. "It worked" is just as useful as "it didn't".

Most of this needs nothing but your tinySA and the short cable that came with it.

## Before you start

1. **Never connect a radio straight to the tinySA.** Always go through attenuators rated for the radio's power. Part 4 is the only part that uses a radio, and you can skip it.
2. Make a note of your **model** (Basic, Ultra or Ultra+) and its **hardware version**. On stock firmware it's under CONFIG > VERSION. On SpecStik it's on the About screen in Settings.
3. If you haven't installed SpecStik before, read the [user guide](USER-GUIDE.md#install) first. The Windows kit saves a full copy of your tinySA before it installs anything, so you can always go back.

## Part 1: Install and start (everyone)

| Step | Do this | You should see |
|---|---|---|
| 1.1 | Install the new release (see the [user guide](USER-GUIDE.md#install)). | The installer finishes with no errors. |
| 1.2 | Switch the tinySA off and on. | The SpecStik Home screen, straight away. |
| 1.3 | Look at the top right of the Home screen. | The new version number, for example `0.8.4-test`. |
| 1.4 | Look at the top bar. | The battery level, and **Cal OK** (or **No cal** in red). |

If you see **No cal** after updating from old stock firmware, that's expected. Run Level Cal (step 3.2) and it should change to **Cal OK**.

## Part 2: Screens (no equipment needed)

Tap through each item. Put a tick next to each one that works.

- [ ] **2.1 Help:** tap the top bar of any screen. A short help page opens. **Back** returns you to the same screen.
- [ ] **2.2 Menu from anywhere:** tap **DT** at the top left of any screen. You're back on Home.
- [ ] **2.3 Themes:** Settings > Theme. Tap it a few times. Each theme is readable.
- [ ] **2.4 Screen turning:** Settings > Screen. Try Portrait, Flipped and Landscape. Taps land where you touch in each one.
- [ ] **2.5 Scan a band:** open it, pick a group, then a band. A live trace appears. Tap a signal and the marker goes there. **Peak** jumps to the strongest signal.
- [ ] **2.6 Scan a band, Custom:** pick **Custom** at the end of the band list. It asks for a start and stop frequency first. Type them, tap **Done**, and that range is shown.
- [ ] **2.7 Find noise:** open it, pick a range. The number moves when you bring a noise source (a phone charger, an LED bulb) near the antenna.
- [ ] **2.8 Find noise, Custom range:** type a start and stop. **Back** on that screen takes you back to the range list.
- [ ] **2.9 Is it real?:** mark a signal on Scan a band, then open Is it real?. You get an answer.
- [ ] **2.10 Test a receiver:** pick a band. Tap the level number (for example `S9 (-73 dBm)`). A keypad opens so you can type a level. The **-** and **+** buttons also change it.
- [ ] **2.11 Check my radio, Help:** with Settings > Screen on Portrait, open Check my radio and tap the top bar. The help page says the screen is always sideways.
- [ ] **2.12 Ultra only, Expert:** Home > Expert asks first, then opens the stock screens. Getting back to SpecStik works, the right way up.

## Part 3: With the short cable (no other equipment)

Connect the short cable between the CAL jack and the input jack, the same way as for Level Cal.

| Step | Do this | You should see |
|---|---|---|
| 3.1 | Settings > Calibrate > **Self Test**. Wait about a minute. | Every test says PASS. The Basic shows 12 tests and the Ultra 14. On the Basic, the title says **Self Test finished** when it's done. |
| 3.2 | Settings > Calibrate > **Level Cal**. Wait. | It finishes, and the top bar shows **Cal OK**. |
| 3.3 | Scan a band, any HF band, with the cable still connected. | A clean, flat trace with no big spikes. |

If a test says FAIL, take a photo of the screen and include it in your report.

## Part 4: With test equipment (only if you have it)

Skip this part if you don't have a calibrated signal source, a power meter, or a radio and the right attenuators.

- [ ] **4.1 Watts:** key a radio into a dummy load through known attenuators. Does Check my radio show the same power as your power meter?
- [ ] **4.2 Harmonics:** does a radio you know is clean get PASS, and one you know is dirty get FAIL?
- [ ] **4.3 Weak harmonics:** add 10 dB more attenuation and measure again. The dBc numbers for real harmonics should stay about the same. If a number changes by several dB, mention it: it may be noise, not a harmonic (see issue #27).
- [ ] **4.4 Test a receiver:** does S9 from SpecStik read near S9 on a receiver with a decent S-meter?
- [ ] **4.5 Level accuracy:** feed a known signal (for example -20 dBm) and compare with what SpecStik shows.

## Part 5: What's new in this release

Each release fixes or adds a few things. These are the most useful to check, because nobody has tried them on real hardware yet.

**0.8.4-test**
- [ ] Test a receiver: tapping the level opens the keypad (step 2.10). Fixes #23.
- [ ] Scan a band: Custom asks for the range first (step 2.6). Fixes #24.
- [ ] Screenshots in portrait: with Settings > Screen on Portrait, a USB `capture` gives a whole picture (it arrives turned on its side). Fixes #26. Only if you use the USB console.
- [ ] Basic: Self Test and Level Cal say **finished** when they're done (step 3.1).
- [ ] Check my radio Help mentions that the screen is always sideways (step 2.11).
- [ ] The version number over USB (`info` or `version`) matches the Home screen. Fixes #22.
- [ ] **New: waterfall.** Settings > Waterfall, turn it On. Scan a band and Manual show a scrolling colour history under the graph, newest at the top. Strong signals show as bright lines. Is it real? stays as before. Try it in portrait and landscape. From #25, thanks to Damien0505. Not yet tried on a Basic.

## How to report

Open an [issue](https://github.com/HamRadioDude/SpecStik/issues), or add a comment to the testing issue (#5). Copy this and fill it in:

```
Model and hardware version:
SpecStik version (top right of Home):
Came from (stock version or older SpecStik):
Parts I tested: 1 / 2 / 3 / 4 / 5
What worked:
What didn't (and what you saw instead):
```

A photo of the screen helps a lot when something looks wrong. If something goes badly wrong, the stock firmware goes back on the same way you installed SpecStik, and the tinySA is not harmed.

Thank you. Every report makes SpecStik better for everyone.
