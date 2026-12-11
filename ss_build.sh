#!/bin/sh
# Build the SpecStik firmware into release/.
#
# Needs the compiler the tinySA firmware is developed with: Arm GNU Toolchain
# 11.3.Rel1 (arm-none-eabi-gcc 11.3.1). Other GCC versions lay the code out
# differently and have not been tested on hardware; set SS_ANY_GCC=1 to try one.
#
# Only the Ultra is built for now. The Basic build is withdrawn until it has
# been reworked and tested on a real unit (issue #1).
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
mkdir -p release
for t in F303; do
  make clean >/dev/null 2>&1 || true
  p=tinySA4; n=Ultra
  make -j8 TARGET=$t VERSION="${p}_${UPSTREAM}-SpecStik-${SS_VERSION}" >/dev/null
  cp build/$p.bin release/SpecStik-$n-$SS_VERSION.bin
  # set the trailer CRC so the SD card update checks the file
  python3 -I tools/fw_crc.py release/SpecStik-$n-$SS_VERSION.bin
done
make clean >/dev/null 2>&1 || true
cd release && sha256sum SpecStik-*-$SS_VERSION.bin > SHA256SUMS-$SS_VERSION.txt && cat SHA256SUMS-$SS_VERSION.txt
