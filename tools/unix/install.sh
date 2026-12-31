#!/bin/sh
# SpecStik installer for the tinySA, for Linux and macOS.
#
#   ./install.sh            put SpecStik on the tinySA
#   ./install.sh stock      put the stock tinySA firmware on instead
#   ./install.sh restore    put back a copy saved earlier
#
# It always saves a copy of what is on the tinySA first, in the backups folder,
# and writes nothing to the tinySA unless that copy saved. It needs dfu-util.
# The firmware files (.bin) go in this folder, or name one as the last argument.

set -u
cd "$(dirname "$0")" || exit 1

USBID=0483:df11
ADDR=0x08000000
LOG="${TMPDIR:-/tmp}/specstik-install-$$.txt"
trap 'rm -f "$LOG"' EXIT

MODE=install
case "${1:-}" in
  stock|restore) MODE=$1; shift ;;
  -h|--help) sed -n '2,11p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
esac
FILE="${1:-}"

say()  { printf '%s\n' "$*"; }
stop() { say ""; say "STOPPED: $1"; shift; for l in "$@"; do say "  $l"; done; say ""; exit 1; }
size() { wc -c < "$1" | tr -d ' '; }
ask()  { printf '%s' "$1"; read -r REPLY || exit 1; }

# dfu-util may need sudo to open the tinySA. Try without first.
DFU=dfu-util
dfu() { $DFU "$@"; }

say ""
case $MODE in
  install) say "SpecStik installer for the tinySA"; WHAT="SpecStik" ;;
  stock)   say "Switch the tinySA to the stock firmware"; WHAT="the stock tinySA firmware" ;;
  restore) say "Put a saved copy back on the tinySA"; WHAT="the saved copy" ;;
esac
say ""

command -v dfu-util >/dev/null 2>&1 || stop "dfu-util is not installed." \
  "Debian, Ubuntu, Raspberry Pi OS:  sudo apt install dfu-util" \
  "Fedora:                           sudo dnf install dfu-util" \
  "Arch:                             sudo pacman -S dfu-util" \
  "macOS, with Homebrew:             brew install dfu-util" \
  "Then run this again."

# ---------------------------------------------------------------------------
# Which file
# ---------------------------------------------------------------------------
if [ "$MODE" = restore ]; then
  if [ -z "$FILE" ]; then
    set -- backups/*.bin
    [ -e "$1" ] || stop "there are no saved copies in the backups folder." \
      "Copies are made by ./install.sh. Or name a copy: ./install.sh restore FILE"
    say "Saved copies:"; n=0
    for f in "$@"; do n=$((n + 1)); say "  $n   $f"; done
    ask "Type the number of the copy to put back: "
    n=0; for f in "$@"; do n=$((n + 1)); [ "$n" = "$REPLY" ] && FILE=$f; done
    [ -n "$FILE" ] || stop "that is not one of the numbers in the list."
  fi
  [ -f "$FILE" ] || stop "$FILE is not a file."
  case $(size "$FILE") in
    131072) MODEL="tinySA"; FULLSIZE=131072; OTHERCHIP='128\*0002Kg' ;;
    262144) MODEL="tinySA Ultra"; FULLSIZE=262144; OTHERCHIP='064\*0002Kg' ;;
    *) stop "$FILE is $(size "$FILE") bytes." \
         "A saved copy is 131072 bytes (tinySA) or 262144 bytes (Ultra)." \
         "This file is not a full copy, so it was not used." ;;
  esac
  say "$FILE is a copy of a $MODEL."
else
  say "Which tinySA do you have?"
  say "  1   tinySA, the original one with the 2.8 inch screen"
  say "  2   tinySA Ultra or Ultra+, with the 4 inch screen"
  ask "Type 1 or 2: "
  case $REPLY in
    1) MODEL="tinySA"; TAG=tinySA; MAXSIZE=118784; FULLSIZE=131072; OTHERCHIP='128\*0002Kg'
       PATTERN="SpecStik-Basic-*.bin"; [ "$MODE" = stock ] && PATTERN="Stock-tinySA-*.bin" ;;
    2) MODEL="tinySA Ultra"; TAG=tinySA-Ultra; MAXSIZE=245760; FULLSIZE=262144; OTHERCHIP='064\*0002Kg'
       PATTERN="SpecStik-Ultra-*.bin"; [ "$MODE" = stock ] && PATTERN="Stock-Ultra-*.bin" ;;
    *) stop "type 1 or 2. Run this again." ;;
  esac
  if [ -z "$FILE" ]; then
    # shellcheck disable=SC2086
    set -- $PATTERN
    [ -e "$1" ] || stop "no file of $WHAT for the $MODEL is in this folder." \
      "Looked for $PATTERN in $(pwd)" \
      "Download it from https://github.com/HamRadioDude/SpecStik/releases" \
      "(the stock files are inside the Windows kit zip), put it here, and run this again." \
      "Or name the file: ./install.sh $([ "$MODE" = stock ] && echo 'stock ')FILE"
    if [ $# -gt 1 ]; then
      say ""; say "There is more than one file for the $MODEL here:"; n=0
      for f in "$@"; do n=$((n + 1)); say "  $n   $f"; done
      ask "Type the number of the one to use: "
      n=0; for f in "$@"; do n=$((n + 1)); [ "$n" = "$REPLY" ] && FILE=$f; done
      [ -n "$FILE" ] || stop "that is not one of the numbers in the list."
    else
      FILE=$1
    fi
  fi
  [ -f "$FILE" ] || stop "$FILE is not a file."
  FWSIZE=$(size "$FILE")
  [ "$FWSIZE" -le "$MAXSIZE" ] || stop "$FILE is too big for the $MODEL." \
    "It is $FWSIZE bytes and the $MODEL holds $MAXSIZE. It may be the file for the other model."
  [ "$FWSIZE" -ge 50000 ] || stop "$FILE is much too small to be firmware for the tinySA." \
    "The download may not have finished. Download it again."
  say "Using $FILE"
fi

# ---------------------------------------------------------------------------
# Find the tinySA in update mode
# ---------------------------------------------------------------------------
say ""
say "Step 1 of 3: put the tinySA in update mode"
say ""
say "  1. Switch the tinySA off."
say "  2. Hold the jog switch in, and switch the tinySA on."
say "  3. Let go after a second. The screen stays black or white."
say "  4. Plug the tinySA into this computer."
say ""
ask "When that is done, press Enter. "
say ""
say "Looking for the tinySA..."
dfu -l > "$LOG" 2>&1
if ! grep -qi "$USBID" "$LOG"; then
  stop "this computer cannot see the tinySA in update mode." \
    "Check the screen is black or white, then try another USB port and cable." \
    "Some cables only charge. Nothing was written to your tinySA."
fi
# Found, but not allowed to open it: ask for sudo once
if grep -qiE "cannot open device|LIBUSB_ERROR_ACCESS|permission" "$LOG"; then
  say "This computer needs your password to talk to the tinySA (sudo)."
  DFU="sudo dfu-util"
  dfu -l > "$LOG" 2>&1 || true
  grep -qi "$USBID" "$LOG" || stop "the tinySA could not be opened, even with sudo." \
    "Nothing was written to your tinySA."
fi
# The list shows the size of the chip: 064*0002Kg is the original tinySA,
# 128*0002Kg is the Ultra. Stop only on a clear mismatch.
if grep -q "$OTHERCHIP" "$LOG"; then
  stop "the tinySA that is plugged in does not look like a $MODEL." \
    "Its memory size belongs to the other model. Check which tinySA is plugged in" \
    "and which one you picked, and run this again." \
    "Nothing was written to your tinySA."
fi
say "Found it."

# ---------------------------------------------------------------------------
# Save a copy first. Nothing is written to the tinySA unless this works.
# ---------------------------------------------------------------------------
if [ "$MODE" != restore ]; then
  say ""
  say "Step 2 of 3: save a copy of what is on the tinySA now"
  mkdir -p backups || stop "the backups folder could not be made here."
  BACKUP="backups/SpecStik-backup-$TAG-$(date +%Y-%m-%d_%H-%M-%S).bin"
  say "Saving to $BACKUP"
  say "This takes up to a minute. Do not unplug the tinySA."
  say ""
  dfu -d $USBID -a 0 -s $ADDR:$FULLSIZE -U "$BACKUP" > "$LOG" 2>&1; RC=$?
  cat "$LOG"
  # made with sudo: hand the copy back to you
  [ "$DFU" != dfu-util ] && [ -e "$BACKUP" ] && sudo chown "$(id -u):$(id -g)" "$BACKUP" backups 2>/dev/null
  if [ $RC -ne 0 ] || [ ! -f "$BACKUP" ] || [ "$(size "$BACKUP")" != "$FULLSIZE" ]; then
    stop "the copy of your tinySA could not be saved, or it is not the right size." \
      "To keep your tinySA safe, $WHAT was NOT put on it." \
      "Check the model you picked, put the tinySA in update mode again, and run this again."
  fi
  say ""
  say "The copy is saved and is the right size, $FULLSIZE bytes."
else
  say ""
  ask "Put $FILE back on the $MODEL? This replaces what is on it now. Type y to go on: "
  case $REPLY in y|Y) ;; *) stop "nothing was written to your tinySA." ;; esac
fi

# ---------------------------------------------------------------------------
# Write
# ---------------------------------------------------------------------------
say ""
say "Step 3 of 3: put $WHAT on the tinySA"
say "This takes up to a minute. Do not unplug the tinySA."
say "A warning about a missing DFU suffix is normal."
say ""
dfu -d $USBID -a 0 -s $ADDR -D "$FILE" > "$LOG" 2>&1; RC=$?
cat "$LOG"
if ! grep -q "File downloaded successfully" "$LOG" && { [ $RC -ne 0 ] || ! grep -q "Download done" "$LOG"; }; then
  stop "putting $WHAT on the tinySA did not finish." \
    "The tinySA is not damaged. Put it in update mode again (hold the jog switch" \
    "in while switching on) and run this again." \
    "${BACKUP:+Or put back the copy saved a moment ago: ./install.sh restore $BACKUP}"
fi

say ""
say "Done: $WHAT is on your $MODEL."
say ""
say "  1. Unplug the USB cable, then switch the tinySA off and on again."
case $MODE in
  install) say "  2. Open Calibrate on the Home screen and run Self Test."
           say "  3. If the top bar says NO CAL, run Level Cal too." ;;
  stock)   say "  2. The normal tinySA screen and menus show. Calibration is kept."
           say "  3. To go back to SpecStik, run ./install.sh" ;;
  restore) say "  2. It is now exactly as it was when the copy was saved." ;;
esac
[ -n "${BACKUP:-}" ] && { say ""; say "Your saved copy: $(pwd)/$BACKUP"; say "To put it back: ./install.sh restore"; }
say ""
