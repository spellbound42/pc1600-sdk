# MOON, the game MOON ROVER. The station is packed from station.txt into build/station.c,
# the title picture from title.txt into build/title.c.

TARGET    = MOON
# BLOAD starts MOON at CODE_LOC
AUTOSTART = 1
# The code lies in the RAM module in slot 1, &8000-&BFFF, the data in the internal RAM.
CODE_LOC  = 0x80C5
# The data has to end below &EBD7: the work area of the CE-1600F begins there.
DATA_LOC  = 0xC0C5
# Smaller code. Not with a higher --max-allocs-per-node: SDCC 4.2.0 then makes wrong code of a shift
# by a variable.
CFLAGS    = --opt-code-size
HEADERS   = effects.h levels.h station.h
OBJECTS   = $(addprefix build/, main.rel effects.rel levels.rel station.rel title.rel)

include ../../sdk/mk/pc1600.mk

build/station.c: packstation.py station.txt | build
	python3 packstation.py $@ station.txt

build/title.c: packtitle.py title.txt | build
	python3 packtitle.py $@ title.txt

build/title.rel: build/title.c $(SDK_HEADERS)
	$(SDCC) -I$(PC1600SDK)/include $(CFLAGS) -c -o $@ $<

build/station.rel: build/station.c station.h $(SDK_HEADERS)
	$(SDCC) -I$(PC1600SDK)/include -I. $(CFLAGS) -c -o $@ $<
