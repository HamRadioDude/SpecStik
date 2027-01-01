#!/bin/sh
# Build the SpecStik firmware into release/.
#
# Needs the compiler the tinySA firmware is developed with: Arm GNU Toolchain
# 11.3.Rel1 (arm-none-eabi-gcc 11.3.1). Other GCC versions lay the code out
# differently and have not been tested on hardware; set SS_ANY_GCC=1 to try one.
#
# Ultra: SpecStik on top of the stock firmware. Basic: SpecStik only (see README).
set -e
export TZ=UTC LC_ALL=C               # UTC build so nothing local ends up in the files
GCC_VERSION=$(arm-none-eabi-gcc -dumpversion)
if [ "$GCC_VERSION" != "11.3.1" ] && [ -z "$SS_ANY_GCC" ]; then
  echo "arm-none-eabi-gcc is $GCC_VERSION, need 11.3.1 (Arm GNU Toolchain 11.3.Rel1)" >&2
  exit 1
fi
# Same source, same .bin: the stock "Build Time" uses the last commit's time
SOURCE_DATE_EPOCH=$(git log -1 --format=%ct 2>/dev/null || echo 0)
export SOURCE_DATE_EPOCH
UPSTREAM="v1.4-345-gf38c7d7"          # upstream tinySA commit this is based on
SS_VERSION=$(sed -n 's/^#define SS_VERSION "\(.*\)"/\1/p' ss_ui.c)
# A release is built from committed source only (issue #22); set SS_DIRTY_OK=1 for a build to try out
if [ -n "$(git status --porcelain --untracked-files=no 2>/dev/null)" ] && [ -z "$SS_DIRTY_OK" ]; then
  echo "uncommitted changes: commit them first, or set SS_DIRTY_OK=1 for a build that is not a release" >&2
  exit 1
fi
mkdir -p release
for t in F072 F303; do
  make clean >/dev/null 2>&1 || true
  if [ $t = F303 ]; then p=tinySA4; n=Ultra; else p=tinySA; n=Basic; fi
  make -j8 TARGET=$t VERSION="${p}_${UPSTREAM}-SpecStik-${SS_VERSION}" >/dev/null
  cp build/$p.bin release/SpecStik-$n-$SS_VERSION.bin
  if [ $t = F303 ]; then              # the SD card flasher runs from RAM and must call nothing in flash (#35):
                                      # only its own fwu_ code, and only at its RAM addresses (0x1000xxxx)
    bad=$(arm-none-eabi-objdump -d -j .ram4_init build/$p.elf | grep -E '\s(bl|blx|b|b\.w|b\.n)\s+[0-9a-f]+ <' | grep -v -E '\s1000[0-9a-f]{4} <fwu_' || true)
    if [ -n "$bad" ]; then
      echo "the SD card flasher calls code in flash, which an update erases:" >&2
      echo "$bad" >&2
      exit 1
    fi
  fi
  if [ $t = F303 ]; then              # set the trailer CRC so the SD card update checks the file
    python3 -I tools/fw_crc.py release/SpecStik-$n-$SS_VERSION.bin
    if [ "$(tail -c 4 release/SpecStik-$n-$SS_VERSION.bin | od -An -tx1 | tr -d ' \n')" = "ffffffff" ]; then
      echo "release/SpecStik-$n-$SS_VERSION.bin: the trailer CRC is not set" >&2
      exit 1
    fi
  fi
  # the version the device reports must be the one this script asked for
  if ! grep -a -q "${p}_${UPSTREAM}-SpecStik-${SS_VERSION}" release/SpecStik-$n-$SS_VERSION.bin; then
    echo "release/SpecStik-$n-$SS_VERSION.bin: does not carry version ${p}_${UPSTREAM}-SpecStik-${SS_VERSION}" >&2
    exit 1
  fi
done
make clean >/dev/null 2>&1 || true
cd release && sha256sum SpecStik-*-$SS_VERSION.bin > SHA256SUMS-$SS_VERSION.txt && cat SHA256SUMS-$SS_VERSION.txt
