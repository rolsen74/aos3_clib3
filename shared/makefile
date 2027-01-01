# The runtime image uses standard 32-bit Hunk relocations.
include toolchain.mk ../src/objects.mk
PYTHON ?= python3
VAMOS ?= vamos
OUTPUT ?= ../bin
TARGET := clib3.library
INSTALLDIR ?= /mnt/d/WinUAE_Share
INSTALLNAME ?= $(TARGET)
OBJDIR := $(if $(filter $(abspath ../bin),$(abspath $(OUTPUT))),../obj/shared,$(OUTPUT)/obj)
CFLAGS ?= -Os -fno-builtin
LIBGCC ?= $(abspath $(shell $(CLANG) -print-resource-dir)/../../../sdk/clib3/lib/libgcc.a)
PROFILE := ../obj/runtime

WITH_UNIX := $(if $(filter 1,$(SHARED_UNIX)),1,0)
WITH_NET := $(if $(filter 1,$(SHARED_NET)),1,0)
PROFILE_FLAGS := -DCLIB3_WITH_UNIX=$(WITH_UNIX) -DCLIB3_WITH_NET=$(WITH_NET)
PROFILE_STAMP := $(OBJDIR)/.profile-$(WITH_UNIX)-$(WITH_NET)

HEADERS := $(shell find ../include -type f -name '*.h')

.PHONY: all install clean test libc-test

all: $(OUTPUT)/$(TARGET) $(OBJDIR)/libclib3-import.a $(OBJDIR)/clib3crt0.o

install: $(OUTPUT)/$(TARGET)
	$(call status,Installing,$(INSTALLDIR)/$(INSTALLNAME))
	$(Q)install -D -m 755 "$<" "$(INSTALLDIR)/$(INSTALLNAME)"

$(OUTPUT) $(OBJDIR):
	$(Q)mkdir -p "$@"

$(OBJDIR)/library.o: library.c interface.h version.h exports.def $(PROFILE_STAMP) | $(OBJDIR)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) $(NDK_CFLAGS) $(PROFILE_FLAGS) -c "$<" -o "$@"

$(OBJDIR)/runtime.o: runtime.c interface.h | $(OBJDIR)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -c "$<" -o "$@"

$(OBJDIR)/client.o: client.c interface.h version.h $(PROFILE_STAMP) | $(OBJDIR)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) $(PROFILE_FLAGS) -c "$<" -o "$@"

$(OBJDIR)/constructors.o: ../src/stdlib_constructor_begin.c interface.h $(HEADERS) | $(OBJDIR)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -DCLIB2_HUNK_LISTS \
		-DCLIB3_BUILDING_RUNTIME -DCLIB3_SHARED_RUNTIME -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OBJDIR)/main.o: ../src/stdlib_main.c interface.h $(HEADERS) | $(OBJDIR)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) $(NDK_CFLAGS) -DCLIB2_HUNK_LISTS \
		-DCLIB3_BUILDING_RUNTIME -DCLIB3_SHARED_RUNTIME -DUSE_64_BIT_INTS -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OBJDIR)/clib3crt0.o: entry.S | $(OBJDIR)
	$(call status,Assembling,$(notdir $<))
	$(Q)$(CC) -m68000 -c "$<" -o "$@"

# Prefer math's FP-capable stdio and wchar implementations.
UNIX_PROFILE := $(if $(filter 1,$(SHARED_UNIX)),$(UNIX_NAMES))
NET_PROFILE := $(if $(filter 1,$(SHARED_NET)),$(NET_NAMES))
MATH_OBJECTS := $(addprefix $(PROFILE)/libm_objs/,$(MATH_NAMES))
C_OBJECTS := $(addprefix $(PROFILE)/libc_objs/,    $(filter-out $(MATH_NAMES) $(UNIX_PROFILE) $(NET_PROFILE) stdlib_constructor_begin.o stdlib_main.o,$(C_NAMES)))
UNIX_OBJECTS := $(addprefix $(PROFILE)/libunix_objs/,$(filter-out $(MATH_NAMES) $(NET_PROFILE) stdlib_main.o,$(UNIX_PROFILE)))
NET_OBJECTS := $(addprefix $(PROFILE)/libnet_objs/,$(filter-out $(MATH_NAMES),$(NET_PROFILE)))
OBJECTS := $(C_OBJECTS) $(MATH_OBJECTS) $(UNIX_OBJECTS) $(NET_OBJECTS)
SUPPORT := $(PROFILE)/libamiga_objs/libamiga.a $(PROFILE)/libdebug_objs/libdebug.a
$(PROFILE_STAMP): | $(OBJDIR)
	$(Q)rm -f "$(OBJDIR)"/.profile-*
	$(Q)touch "$@"

$(OBJDIR)/vectors.o: vectors.c interface.h exports.def $(PROFILE_STAMP)
	$(call status,Compiling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) $(PROFILE_FLAGS) -c "$<" -o "$@"

$(OBJDIR)/imports.o: imports.S interface.h exports.def $(PROFILE_STAMP)
	$(call status,Assembling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(PROFILE_FLAGS) -c "$<" -o "$@"

$(OBJDIR)/dispatch.o: dispatch.S exports.def $(PROFILE_STAMP)
	$(call status,Assembling,$(notdir $<))
	$(Q)$(CC) -m68000 $(CPPFLAGS) $(PROFILE_FLAGS) -c "$<" -o "$@"

$(OBJDIR)/libclib3-import.a: $(OBJDIR)/client.o $(OBJDIR)/imports.o
	$(call status,Archiving,$(notdir $@))
	$(Q)$(AR) rcs "$@" $^

$(OBJDIR)/runtime.hunk: $(OBJDIR)/vectors.o $(OBJDIR)/runtime.o $(OBJDIR)/constructors.o $(OBJDIR)/main.o $(OBJECTS) $(SUPPORT) $(LIBGCC) ../src/objects.mk
	$(call status,Linking,$(notdir $@))
	$(Q)$(LD) -e _clib3_runtime_main --strip-debug -o "$@" $(filter-out ../src/objects.mk,$^)

$(OBJDIR)/runtime.bin: $(OBJDIR)/runtime.hunk pack-runtime.py
	$(call status,Packing,$(notdir $@))
	$(Q)$(PYTHON) pack-runtime.py "$<" "$@"

$(OBJDIR)/image.o: image.S $(OBJDIR)/runtime.bin
	$(call status,Assembling,$(notdir $<))
	$(Q)$(CC) -m68000 -DCLIB3_IMAGE='"$(OBJDIR)/runtime.bin"' -c "$<" -o "$@"

$(OUTPUT)/$(TARGET): $(OBJDIR)/library.o $(OBJDIR)/dispatch.o $(OBJDIR)/image.o | $(OUTPUT)
	$(call status,Linking,$(notdir $@))
	$(Q)$(LD) -e __start -o "$@" $^

$(OBJDIR)/smoke: smoke.c interface.h exports.def $(HEADERS) $(OBJDIR)/clib3crt0.o $(OBJDIR)/libclib3-import.a
	$(call status,Linking,$(notdir $@))
	$(Q)$(CLANG) --no-default-config --target=m68k-unknown-amigaos3 -m68000 -Os -fno-builtin $(PROFILE_FLAGS) \
		-nostdlib -fuse-ld=lld -I../include "$(OBJDIR)/clib3crt0.o" smoke.c \
		"$(OBJDIR)/libclib3-import.a" "$(LIBGCC)" -Wl,-e,_entry -o "$@"

$(OBJDIR)/CLib3Test: ../test_programs/libc_regression.c $(HEADERS) $(OBJDIR)/clib3crt0.o $(OBJDIR)/libclib3-import.a $(LIBGCC)
	$(call status,Linking,$(notdir $@))
	$(Q)$(CC) -m68000 -Os -fno-builtin $(PROFILE_FLAGS) -nostdlib -fuse-ld=lld -I../include \
		"$(OBJDIR)/clib3crt0.o" "$<" "$(OBJDIR)/libclib3-import.a" "$(LIBGCC)" -Wl,-e,_entry -o "$@"

libc-test: $(OBJDIR)/CLib3Test

test: all $(OBJDIR)/smoke libc-test
	$(call status,Testing,smoke)
	$(Q)./test.sh "$(VAMOS)" "$(abspath $(OUTPUT))" "$(abspath $(OBJDIR)/smoke)" "$(abspath $(OBJDIR)/CLib3Test)"

$(addprefix $(OBJDIR)/,library.o runtime.o client.o constructors.o main.o clib3crt0.o vectors.o imports.o dispatch.o image.o): makefile toolchain.mk

clean:
	$(Q)rm -rf "$(OBJDIR)"
	$(Q)rm -f "$(OUTPUT)/$(TARGET)"
