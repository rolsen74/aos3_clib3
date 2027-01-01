# The resident image uses GNU ld's Amiga data-to-data relocation table.
CC = m68k-amigaos-gcc
LD = m68k-amigaos-ld
NM = m68k-amigaos-nm
AR = m68k-amigaos-ar
PYTHON ?= python3
CLANG ?= clang
VAMOS ?= vamos
OUTPUT ?= ../bin
OBJDIR := $(if $(filter $(abspath ../bin),$(abspath $(OUTPUT))),../obj/shared,$(OUTPUT)/obj)
CFLAGS ?= -Os
LIBGCC ?= $(shell $(CC) -m68000 -print-libgcc-file-name)
LD_SCRIPT ?= $(shell $(CC) -print-file-name=ldscripts/amiga_bss.x)
PROFILE := ../obj/small_data

HEADERS := $(shell find ../include -type f -name '*.h')

.PHONY: all clean test

GENERATED := $(OUTPUT)/vectors.S $(OUTPUT)/imports.S $(OUTPUT)/exports.txt \
    $(patsubst ../include/%,$(OUTPUT)/include/%,$(HEADERS))

all: $(OUTPUT)/clib3.library $(OUTPUT)/libclib3-import.a $(OBJDIR)/clib3crt0.o $(GENERATED)

$(OUTPUT) $(OBJDIR):
	mkdir -p "$@"

$(OBJDIR)/resident.o: resident.c interface.h version.h | $(OBJDIR)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fno-toplevel-reorder -c "$<" -o "$@"

$(OBJDIR)/runtime.o: runtime.c interface.h | $(OBJDIR)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -c "$<" -o "$@"

$(OBJDIR)/client.o: client.c interface.h version.h | $(OBJDIR)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -ffixed-a4 -c "$<" -o "$@"

$(OBJDIR)/constructors.o: ../src/stdlib_constructor_begin.c interface.h $(HEADERS) | $(OBJDIR)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -DSMALL_DATA -DCLIB2_HUNK_LISTS \
		-DCLIB3_SHARED_RUNTIME -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OBJDIR)/main.o: ../src/stdlib_main.c interface.h $(HEADERS) | $(OBJDIR)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -DSMALL_DATA -DCLIB2_HUNK_LISTS \
		-DCLIB3_SHARED_RUNTIME -DUSE_64_BIT_INTS -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OBJDIR)/run.o: run.S | $(OBJDIR)
	$(CC) -m68000 -c "$<" -o "$@"

$(OBJDIR)/clib3crt0.o: entry.S | $(OBJDIR)
	$(CC) -m68000 -c "$<" -o "$@"

# Prefer math's FP-capable stdio and wchar implementations and optionally
# select the Unix and net profiles from the resident's object manifest.
-include $(PROFILE)/shared-objects.mk
UNIX_NAMES := $(if $(filter 1,$(SHARED_UNIX)),$(UNIX_NAMES))
NET_NAMES := $(if $(filter 1,$(SHARED_NET)),$(NET_NAMES))
MATH_OBJECTS := $(addprefix $(PROFILE)/libm_objs/,$(MATH_NAMES))
C_OBJECTS := $(addprefix $(PROFILE)/libc_objs/,    $(filter-out $(MATH_NAMES) $(UNIX_NAMES) $(NET_NAMES) stdlib_constructor_begin.o stdlib_main.o,$(C_NAMES)))
UNIX_OBJECTS := $(addprefix $(PROFILE)/libunix_objs/,$(filter-out $(MATH_NAMES) $(NET_NAMES) stdlib_main.o,$(UNIX_NAMES)))
NET_OBJECTS := $(addprefix $(PROFILE)/libnet_objs/,$(filter-out $(MATH_NAMES),$(NET_NAMES)))
OBJECTS := $(C_OBJECTS) $(MATH_OBJECTS) $(UNIX_OBJECTS) $(NET_OBJECTS)
SUPPORT := $(PROFILE)/libamiga_objs/libamiga.a $(PROFILE)/libdebug_objs/libdebug.a
PROFILE_STAMP := $(OUTPUT)/.profile-$(if $(UNIX_NAMES),unix,native)-$(if $(NET_NAMES),net,local)

$(PROFILE_STAMP): | $(OUTPUT)
	rm -f "$(OUTPUT)"/.profile-*
	touch "$@"

$(GENERATED) &: makefile generate.py interface.h $(LIBGCC) $(OBJECTS) $(SUPPORT) $(HEADERS) $(PROFILE_STAMP) | $(OUTPUT)
	test -n "$(strip $(C_OBJECTS))" && test -n "$(strip $(MATH_OBJECTS))"
	rm -rf "$(OUTPUT)/include"
	mkdir -p "$(OUTPUT)/include"
	cp -R ../include/. "$(OUTPUT)/include/"
	$(PYTHON) generate.py --profile "$(notdir $(PROFILE_STAMP))" --nm "$(NM)" --libgcc "$(LIBGCC)" --include ../include --output "$(OUTPUT)" $(OBJECTS)

$(OBJDIR)/vectors.o: $(OUTPUT)/vectors.S | $(OBJDIR)
	$(CC) -m68000 -c "$(OUTPUT)/vectors.S" -o "$@"

$(OBJDIR)/imports.o: $(OUTPUT)/imports.S | $(OBJDIR)
	$(CC) -m68000 -c "$(OUTPUT)/imports.S" -o "$@"

$(OUTPUT)/libclib3-import.a: $(OBJDIR)/client.o $(OBJDIR)/imports.o | $(OUTPUT)
	$(AR) rcs "$@" $^

$(OUTPUT)/clib3.library: $(OBJDIR)/resident.o $(OBJDIR)/run.o $(OBJDIR)/runtime.o 		$(OBJDIR)/vectors.o $(OBJDIR)/constructors.o $(OBJDIR)/main.o $(OBJECTS) $(SUPPORT) | $(OUTPUT)
	$(LD) -m amiga_bss -T "$(LD_SCRIPT)" -amiga-datadata-reloc -o "$@" 		$^ "$(LIBGCC)"

$(OUTPUT)/smoke: smoke.c interface.h $(OBJDIR)/clib3crt0.o $(OUTPUT)/libclib3-import.a $(GENERATED)
	$(CLANG) --target=m68k-unknown-amigaos3 -m68000 -Os -ffixed-a4 -fno-builtin \
		-nostdlib -fuse-ld=lld -I"$(OUTPUT)/include" "$(OBJDIR)/clib3crt0.o" smoke.c \
		"$(OUTPUT)/libclib3-import.a" "$(LIBGCC)" -Wl,-e,_entry -o "$@"

test: all $(OUTPUT)/smoke
	./test.sh "$(VAMOS)" "$(abspath $(OUTPUT))"

clean:
	rm -rf "$(OUTPUT)/include" "$(OBJDIR)"
	rm -f "$(OUTPUT)"/.profile-* $(addprefix "$(OUTPUT)"/,		clib3.library libclib3-import.a clib3crt0.o exports.txt vectors.S imports.S \
		resident.o runtime.o client.o constructors.o main.o run.o vectors.o imports.o smoke)
