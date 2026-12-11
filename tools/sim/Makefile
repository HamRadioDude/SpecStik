# SpecStik PC simulator: renders every screen for both models into out/
#   make -C tools/sim          -> out/basic/*.png, out/ultra/*.png
# Needs a host C compiler and Python 3 with Pillow (PPM -> PNG).
ROOT = ../..
OUT  = out
CC  ?= cc
CFLAGS = -O1 -Wall -Wno-unused-function -I. -I$(OUT)

all: basic ultra

# The stock font sources include "nanovna.h" from their own folder: use copies
$(OUT)/Font7x13b.c $(OUT)/Font10x14.c: $(OUT)/%: $(ROOT)/%
	@mkdir -p $(OUT)
	cp $< $@

$(OUT)/sim-basic: sim.c nanovna.h $(ROOT)/ss_ui.c $(ROOT)/dt_qr.c $(OUT)/Font7x13b.c $(OUT)/Font10x14.c
	cp nanovna.h $(OUT)/nanovna.h
	$(CC) $(CFLAGS) -o $@ sim.c $(ROOT)/dt_qr.c $(OUT)/Font7x13b.c $(OUT)/Font10x14.c -lm

$(OUT)/sim-ultra: sim.c nanovna.h $(ROOT)/ss_ui.c $(ROOT)/dt_fonts.c $(ROOT)/dt_qr.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -DTINYSA4 -o $@ sim.c $(ROOT)/dt_fonts.c $(ROOT)/dt_qr.c -lm

basic ultra: %: $(OUT)/sim-%
	@mkdir -p $(OUT)/$@
	$< $(OUT)/$@
	python3 ppm2png.py $(OUT)/$@

clean:
	rm -rf $(OUT)

.PHONY: all basic ultra clean
