# Common build rules for PC-1600 programs. Set in the project Makefile, before the include:
#
#   TARGET     name of the .BIN
#   OBJECTS    objects of the project, in build/
#   HEADERS    headers of the project
#   CODE_LOC   load address, crt0 is linked first and starts here
#   DATA_LOC   above the code
#
# Optional:
#
#   BUILD      folder of the objects, default build. Several variants of a program need one each
#   CFLAGS     further options of the compiler, e.g. -DNAME for a variant
#   AUTOSTART  any value: BLOAD starts the program at CODE_LOC (auto-start address in the header)

PC1600SDK := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))..)
SDK_BUILD  = $(PC1600SDK)/build
SDK_HEADERS = $(wildcard $(PC1600SDK)/include/*.h $(PC1600SDK)/include/*/*.h)

SDCC     = sdcc -mz80
BUILD   ?= build


all: $(TARGET).BIN

$(TARGET).BIN: $(BUILD)/$(TARGET).ihx sdk
	$(SDK_BUILD)/makePC1600 $(if $(AUTOSTART),-x $(CODE_LOC)) $< $@

$(BUILD)/$(TARGET).ihx: $(OBJECTS) sdk
	$(SDCC) --no-std-crt0 --code-loc $(CODE_LOC) --data-loc $(DATA_LOC) \
	    -o $@ $(SDK_BUILD)/crt0.rel $(OBJECTS) $(SDK_BUILD)/libpc1600.lib

$(BUILD)/%.rel: %.c $(HEADERS) $(SDK_HEADERS) | $(BUILD)
	$(SDCC) -I$(PC1600SDK)/include $(CFLAGS) -c -o $@ $<

sdk:
	$(MAKE) -C $(PC1600SDK)

$(BUILD):
	mkdir -p $@

cleanall: clean
	rm -f $(TARGET).BIN

clean:
	rm -rf $(BUILD)

.PHONY: all sdk clean cleanall
