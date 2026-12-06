# Build rules for a stub of the SDK test suite. A stub Makefile includes only this file.
# The stub is stub.c in the including directory, the result STUB.BIN and build/STUB.map.

AGENT    := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
TARGET    = STUB
OBJECTS   = build/stub.rel build/agent.rel
HEADERS   = $(AGENT)/agent.h
CODE_LOC  = 0xD000
DATA_LOC  = 0xE800

include $(AGENT)/../../mk/pc1600.mk

$(BUILD)/agent.rel: $(AGENT)/agent.c $(HEADERS) $(SDK_HEADERS) | $(BUILD)
	$(SDCC) -I$(PC1600SDK)/include -c -o $@ $<
