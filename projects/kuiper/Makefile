# KUIPER, the game KUIPER BELT. The pictures are text files: packsprites.py packs those of the objects from
# sprites.txt into build/sprites.c, packtitle.py the title picture from title.txt into build/title.c.

TARGET    = KUIPER
# BLOAD starts KUIPER at CODE_LOC
AUTOSTART = 1
CODE_LOC  = 0xC0C5
# The data has to end below &EBD7: the work area of the CE-1600F begins there.
DATA_LOC  = 0xEA54
CFLAGS    = --opt-code-size
HEADERS   = effects.h journey.h pictures.h screens.h
OBJECTS   = $(addprefix build/, main.rel effects.rel journey.rel screens.rel sprites.rel title.rel)

include ../../sdk/mk/pc1600.mk

build/sprites.c: packsprites.py sprites.txt | build
	python3 packsprites.py $@ sprites.txt

build/title.c: packtitle.py title.txt | build
	python3 packtitle.py $@ title.txt

build/sprites.rel build/title.rel: build/%.rel: build/%.c pictures.h $(SDK_HEADERS)
	$(SDCC) -I$(PC1600SDK)/include -I. $(CFLAGS) -c -o $@ $<
