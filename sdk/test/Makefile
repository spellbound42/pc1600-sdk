# Builds all stubs of the SDK test suite.

STUBS := $(patsubst %/Makefile,%,$(wildcard rom/*/Makefile util/*/Makefile game/*/Makefile engine2d/*/Makefile))

all clean cleanall:
	@for d in $(STUBS); do $(MAKE) -C $$d $@ || exit 1; done

.PHONY: all clean cleanall
