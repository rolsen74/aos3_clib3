include shared/toolchain.mk

.PHONY: all shared shared-test libc-test sdk-support install clean realclean

all: shared

shared:
	$(Q)$(MAKE) -C src TYPE=runtime shared-objects
	$(Q)$(MAKE) -C shared

shared-test: shared
	$(Q)$(MAKE) -C shared test

libc-test: shared
	$(Q)$(MAKE) -C shared libc-test

sdk-support:
	$(Q)$(MAKE) -C src TYPE=sdk_support sdk-support

install: shared
	$(Q)$(MAKE) -C shared install

clean realclean:
	$(Q)$(MAKE) -C src $@
	$(Q)$(MAKE) -C shared clean
