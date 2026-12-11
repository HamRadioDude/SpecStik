# SpecStik PC simulator: renders every screen for both models into out/
#   make -C tools/sim          -> out/basic/*.png, out/ultra/*.png
# Needs a host C compiler and Python 3 with Pillow (PPM -> PNG).
ROOT = ../..
OUT  = out
CC  ?= cc
CFLAGS = -O1 -Wall -Wno-unused-function -I.

all: basic ultra

$(OUT)/sim-basic: sim.c nanovna.h $(ROOT)/ss_ui.c $(ROOT)/dt_fonts_basic.c $(ROOT)/dt_qr.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -I$(ROOT) -o $@ sim.c $(ROOT)/dt_fonts_basic.c $(ROOT)/dt_qr.c -lm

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
