# FB, file browser, in two variants from one source. make builds both.
#
#   FB.BIN    without RAM expansion, loads at 0xC0C5
#   FBD.BIN   with S3 directories, sorted lists and a filter. Needs RAM of at least 16 KB in S1 as extension memory,
#             S0 from 0x8000. Code from 0x80C5, data in the internal RAM: the ROM switches page 2
#             while it reads S2 or draws, the buffers it gets must stay visible.
#
# DATA_LOC behind all code areas, the entries of the panes behind the data (paneInit). Both
# checked by test/conftest.py.

VARIANT  ?= FB
TARGET    = $(VARIANT)
# BLOAD starts FB at CODE_LOC
AUTOSTART = 1
HEADERS   = pane.h view.h menu.h ops.h

ifeq ($(VARIANT),FBD)
BUILD     = build/fbd
CFLAGS    = -DFEATURE_DIRS -DFEATURE_SORT -DFEATURE_FILTER -DPANE_MAX_ENTRIES=128
CODE_LOC  = 0x80C5
DATA_LOC  = 0xC0C5
else
BUILD     = build
CODE_LOC  = 0xC0C5
DATA_LOC  = 0xE3E0
endif

OBJECTS   = $(addprefix $(BUILD)/, main.rel pane.rel view.rel menu.rel ops.rel)

.DEFAULT_GOAL := variants

include ../../sdk/mk/pc1600.mk

variants:
	$(MAKE) VARIANT=FB all
	$(MAKE) VARIANT=FBD all

.PHONY: variants
