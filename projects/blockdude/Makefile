# BLOCKDUD, Block Dude. The levels are packed from levels/*.txt into build/levels.c.

TARGET    = BLOCKDUD
# BLOAD starts BLOCKDUD at CODE_LOC
AUTOSTART = 1
HEADERS   = tiles.h levels.h game.h password.h
CODE_LOC  = 0xC0C5
DATA_LOC  = 0xE400
LEVELS    = $(sort $(wildcard levels/level*.txt))
OBJECTS   = $(addprefix build/, main.rel game.rel password.rel tiles.rel levels.rel)

include ../../sdk/mk/pc1600.mk

build/levels.c: packlevels.py $(LEVELS) | build
	python3 packlevels.py $@ $(LEVELS)

build/levels.rel: build/levels.c levels.h $(SDK_HEADERS)
	$(SDCC) -I$(PC1600SDK)/include -I. $(CFLAGS) -c -o $@ $<
