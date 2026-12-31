# SpecStik install script for Linux and macOS

`install.sh` does the same job as the Windows kit: it saves a full copy of your tinySA first, and writes nothing unless that copy saved.

**It has been tested against a stand-in for dfu-util, not yet on a real tinySA from Linux or a Mac.** If you try it, please say how it went in [issue #39](https://github.com/HamRadioDude/SpecStik/issues/39).

## You need

- `dfu-util`: `sudo apt install dfu-util` (Debian, Ubuntu, Raspberry Pi OS), `sudo dnf install dfu-util` (Fedora), `sudo pacman -S dfu-util` (Arch), or `brew install dfu-util` (macOS with Homebrew).
- A USB cable that carries data.
- The firmware `.bin` for your model, from the [releases page](https://github.com/HamRadioDude/SpecStik/releases), in the same folder as `install.sh`.

## Use

```
sh install.sh            # put SpecStik on the tinySA
sh install.sh stock      # put the stock tinySA firmware on (needs a Stock-*.bin, from the Windows kit zip)
sh install.sh restore    # put back a copy saved earlier
```

It asks which tinySA you have, tells you how to start update mode (hold the jog switch in while switching on), saves a copy in `backups/`, and only then installs. If it cannot save the copy, or the tinySA plugged in is not the model you picked, it stops and says so.

If the computer can see the tinySA but is not allowed to open it, the script asks for your password once and carries on with `sudo`.

Your settings and calibration are kept. Keep the `backups` folder.
