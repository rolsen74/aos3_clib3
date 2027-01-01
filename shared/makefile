# The resident image uses GNU ld's Amiga data-to-data relocation table.
CC = m68k-amigaos-gcc
LD = m68k-amigaos-ld
NM = m68k-amigaos-nm
AR = m68k-amigaos-ar
PYTHON ?= python3
CLANG ?= clang
VAMOS ?= vamos
OUTPUT ?= ../bin
CFLAGS ?= -Os
LIBGCC ?= $(shell $(CC) -m68000 -print-libgcc-file-name)
LD_SCRIPT ?= $(shell $(CC) -print-file-name=ldscripts/amiga_bss.x)
PROFILE := ../src/small_data
STATIC_LIBS := ../src/lib/libb

HEADERS := $(shell find ../include -type f -name '*.h')

.PHONY: all clean test

GENERATED := $(OUTPUT)/vectors.S $(OUTPUT)/imports.S $(OUTPUT)/exports.txt \
    $(patsubst ../include/%,$(OUTPUT)/include/%,$(HEADERS))

all: $(OUTPUT)/clib3.library $(OUTPUT)/libclib3-import.a $(OUTPUT)/clib3crt0.o $(GENERATED)

$(OUTPUT):
	mkdir -p "$@"

$(OUTPUT)/resident.o: resident.c interface.h | $(OUTPUT)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fno-toplevel-reorder -c "$<" -o "$@"

$(OUTPUT)/runtime.o: runtime.c interface.h | $(OUTPUT)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -c "$<" -o "$@"

$(OUTPUT)/client.o: client.c interface.h | $(OUTPUT)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -ffixed-a4 -c "$<" -o "$@"

$(OUTPUT)/constructors.o: ../src/stdlib_constructor_begin.c interface.h $(HEADERS) | $(OUTPUT)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -DSMALL_DATA -DCLIB2_HUNK_LISTS \
		-DCLIB3_SHARED_RUNTIME -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OUTPUT)/main.o: ../src/stdlib_main.c interface.h $(HEADERS) | $(OUTPUT)
	$(CC) -m68000 $(CPPFLAGS) $(CFLAGS) -fbaserel -DSMALL_DATA -DCLIB2_HUNK_LISTS \
		-DCLIB3_SHARED_RUNTIME -DUSE_64_BIT_INTS -DNDEBUG -I../include -I../src -c "$<" -o "$@"

$(OUTPUT)/run.o: run.S | $(OUTPUT)
	$(CC) -m68000 -c "$<" -o "$@"

$(OUTPUT)/clib3crt0.o: entry.S | $(OUTPUT)
	$(CC) -m68000 -c "$<" -o "$@"

# Use only the objects in the current static archives. Prefer math's FP-capable
# stdio and wchar implementations and optionally select the Unix and net profiles.
archive_members = $(notdir $(shell $(AR) t $(STATIC_LIBS)/$(1).a 2>/dev/null))
MATH_NAMES := $(call archive_members,libm)
C_NAMES := $(call archive_members,libc)
UNIX_NAMES := $(if $(filter 1,$(SHARED_UNIX)),$(call archive_members,libunix))
NET_NAMES := $(if $(filter 1,$(SHARED_NET)),$(call archive_members,libnet))
MATH_OBJECTS := $(addprefix $(PROFILE)/libm_objs/,$(MATH_NAMES))
C_OBJECTS := $(addprefix $(PROFILE)/libc_objs/,    $(filter-out $(MATH_NAMES) $(UNIX_NAMES) $(NET_NAMES) stdlib_constructor_begin.o stdlib_main.o,$(C_NAMES)))
UNIX_OBJECTS := $(addprefix $(PROFILE)/libunix_objs/,$(filter-out $(MATH_NAMES) $(NET_NAMES) stdlib_main.o,$(UNIX_NAMES)))
NET_OBJECTS := $(addprefix $(PROFILE)/libnet_objs/,$(filter-out $(MATH_NAMES),$(NET_NAMES)))
OBJECTS := $(C_OBJECTS) $(MATH_OBJECTS) $(UNIX_OBJECTS) $(NET_OBJECTS)
SUPPORT := $(STATIC_LIBS)/libamiga.a $(STATIC_LIBS)/libdebug.a
PROFILE_STAMP := $(OUTPUT)/.profile-$(if $(UNIX_NAMES),unix,native)-$(if $(NET_NAMES),net,local)

$(PROFILE_STAMP): | $(OUTPUT)
	rm -f "$(OUTPUT)"/.profile-*
	touch "$@"

$(GENERATED) &: makefile generate.py interface.h $(OBJECTS) $(SUPPORT) $(HEADERS) $(PROFILE_STAMP) | $(OUTPUT)
	test -n "$(strip $(C_OBJECTS))" && test -n "$(strip $(MATH_OBJECTS))"
	rm -rf "$(OUTPUT)/include"
	mkdir -p "$(OUTPUT)/include"
	cp -R ../include/. "$(OUTPUT)/include/"
	$(PYTHON) generate.py --profile "$(notdir $(PROFILE_STAMP))" --nm "$(NM)" --include ../include --output "$(OUTPUT)" $(OBJECTS)

$(OUTPUT)/vectors.o: $(OUTPUT)/vectors.S
	$(CC) -m68000 -c "$(OUTPUT)/vectors.S" -o "$@"

$(OUTPUT)/imports.o: $(OUTPUT)/imports.S
	$(CC) -m68000 -c "$(OUTPUT)/imports.S" -o "$@"

$(OUTPUT)/libclib3-import.a: $(OUTPUT)/client.o $(OUTPUT)/imports.o
	$(AR) rcs "$@" $^

$(OUTPUT)/clib3.library: $(OUTPUT)/resident.o $(OUTPUT)/run.o $(OUTPUT)/runtime.o 		$(OUTPUT)/vectors.o $(OUTPUT)/constructors.o $(OUTPUT)/main.o $(OBJECTS) $(SUPPORT)
	$(LD) -m amiga_bss -T "$(LD_SCRIPT)" -amiga-datadata-reloc -o "$@" 		$^ "$(LIBGCC)"

$(OUTPUT)/smoke: smoke.c interface.h $(OUTPUT)/clib3crt0.o $(OUTPUT)/libclib3-import.a $(GENERATED)
	$(CLANG) --target=m68k-unknown-amigaos3 -m68000 -Os -ffixed-a4 -fno-builtin \
		-nostdlib -fuse-ld=lld -I"$(OUTPUT)/include" "$(OUTPUT)/clib3crt0.o" smoke.c \
		"$(OUTPUT)/libclib3-import.a" -lgcc -Wl,-e,_entry -o "$@"

test: all $(OUTPUT)/smoke
	./test.sh "$(VAMOS)" "$(abspath $(OUTPUT))"

clean:
	rm -rf "$(OUTPUT)/include"
	rm -f "$(OUTPUT)"/.profile-* $(addprefix "$(OUTPUT)"/,		clib3.library libclib3-import.a clib3crt0.o exports.txt vectors.S imports.S \
		resident.o runtime.o client.o constructors.o main.o run.o vectors.o imports.o smoke)
