# Solo Pool, the pool game for one player. packtitle.py packs the title picture from title.txt into build/title.c.

TARGET    = POOL
# BLOAD starts POOL at CODE_LOC
AUTOSTART = 1
CODE_LOC  = 0xC0C5
# The data has to end below &EBD7: the work area of the CE-1600F begins there.
DATA_LOC  = 0xE900
CFLAGS    = --opt-code-size
OBJECTS   = build/main.rel build/title.rel

include ../../sdk/mk/pc1600.mk

build/title.c: packtitle.py title.txt | build
	python3 packtitle.py $@ title.txt

build/title.rel: build/title.c $(SDK_HEADERS)
	$(SDCC) -I$(PC1600SDK)/include $(CFLAGS) -c -o $@ $<
