# PC-1600 SDK: builds the library, the startup code and the host tool into build/
#
# One object per function: each function of a module sits in #ifdef L_<name>, and the build
# compiles the module once per name into build/<layer>/<module>/<name>.rel. A program then links
# only the functions it uses. See README "Link granularity".

SDCC     = sdcc -mz80
SDAR     = sdar
SDAS     = sdasz80
HOSTCC   = gcc

BUILD    = build
ROM      = display graphics keyboard memory file ramdisk timer beep serial bankcall power
UTIL     = console input system memory file format lcd timer gamepad controls sound random
GAME     = sprite scrollring tilemap frame
ENGINE2D = engine breakable edges spawning motion bouncing
HEADERS  = $(wildcard include/*.h include/*/*.h)
OBJECTS  =
CHECKS   =


all: $(BUILD)/libpc1600.lib $(BUILD)/crt0.rel $(BUILD)/makePC1600

# names of the guards in a source file
guards   = $(shell sed -n 's/^.ifdef L_\([A-Za-z0-9_]*\)$$/\1/p' $(1))

# Objects of one module. Each object must define the symbol its guard names.
define module
$(1)_$(2)_OBJECTS := $$(patsubst %,$(BUILD)/$(1)/$(2)/%.rel,$$(call guards,src/$(1)/$(2).c))
OBJECTS += $$($(1)_$(2)_OBJECTS)
CHECKS  += $(BUILD)/$(1)/$(2)/none.ok
$$($(1)_$(2)_OBJECTS): $(BUILD)/$(1)/$(2)/%.rel: src/$(1)/$(2).c $$(HEADERS)
	@mkdir -p $$(@D)
	$$(SDCC) -Iinclude -DL_$$* -c -o $$@ $$<
	@grep -q '^S _$$* Def' $$@ || { echo "$$<: guard L_$$* defines no _$$*" >&2; rm -f $$@; false; }
endef

$(foreach m,$(ROM),$(eval $(call module,rom,$(m))))
$(foreach m,$(UTIL),$(eval $(call module,util,$(m))))
$(foreach m,$(GAME),$(eval $(call module,game,$(m))))
$(foreach m,$(ENGINE2D),$(eval $(call module,engine2d,$(m))))

$(BUILD)/libpc1600.lib: $(OBJECTS) $(CHECKS)
	rm -f $@
	$(SDAR) -rc $@ $(OBJECTS)

# A module compiled without a guard must be empty: nothing outside the guards.
$(BUILD)/%/none.ok: src/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(SDCC) -Iinclude -c -o $(@D)/none.rel $<
	@! grep -E '^A .* size [0-9A-F]*[1-9A-F]' $(@D)/none.rel \
	    || { echo "$<: code or data outside the function guards" >&2; false; }
	@touch $@

$(BUILD)/crt0.rel: crt/crt0.s | $(BUILD)
	$(SDAS) -l -o $@ $<

$(BUILD)/makePC1600: tools/makePC1600.c | $(BUILD)
	$(HOSTCC) -o $@ $<

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
