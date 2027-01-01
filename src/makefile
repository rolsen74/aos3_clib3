# Cross-compile the runtime objects and standalone SDK helper archives.
.DEFAULT_GOAL := shared-objects
include ../shared/toolchain.mk objects.mk

TYPE ?= runtime
BUILD_DIR := ../obj/$(TYPE)
LIBC_OBJS    := $(BUILD_DIR)/libc_objs
LIBUNIX_OBJS := $(BUILD_DIR)/libunix_objs
LIBM_OBJS    := $(BUILD_DIR)/libm_objs
LIBNET_OBJS  := $(BUILD_DIR)/libnet_objs
LIBDEBUG_OBJS := $(BUILD_DIR)/libdebug_objs
LIBAMIGA_OBJS := $(BUILD_DIR)/libamiga_objs

C_OBJECTS     := $(addprefix $(LIBC_OBJS)/,$(C_NAMES))
UNIX_OBJECTS  := $(addprefix $(LIBUNIX_OBJS)/,$(UNIX_NAMES))
MATH_OBJECTS  := $(addprefix $(LIBM_OBJS)/,$(MATH_NAMES))
NET_OBJECTS   := $(addprefix $(LIBNET_OBJS)/,$(NET_NAMES))
DEBUG_OBJECTS := $(addprefix $(LIBDEBUG_OBJS)/,$(DEBUG_NAMES))
AMIGA_OBJECTS := $(addprefix $(LIBAMIGA_OBJS)/,$(AMIGA_NAMES))
OBJECTS := $(C_OBJECTS) $(UNIX_OBJECTS) $(MATH_OBJECTS) $(NET_OBJECTS) $(DEBUG_OBJECTS) $(AMIGA_OBJECTS)

AMIGA_ASM_OBJECTS := $(addprefix $(LIBAMIGA_OBJS)/,amiga_callhooka.o amiga_hookentry.o)
LIBC_ASM_OBJECTS := $(addprefix $(LIBC_OBJS)/,stdlib_getsp.o stdlib_setjmp.o stdlib_swapstack.o)
ASM_OBJECTS := $(AMIGA_ASM_OBJECTS) $(LIBC_ASM_OBJECTS)

WARNINGS = -Wall -Wextra -Wpointer-arith -Wsign-compare -Wmissing-prototypes \
	-Wundef -Wbad-function-cast -Wmissing-declarations -Wunused
OPTIMIZE = -O1 -fomit-frame-pointer
# Release builds compile out checks that jump to shared cleanup labels.
RELEASE_FLAGS = -DNDEBUG -Wno-unused-label
CFLAGS = $(WARNINGS) $(OPTIMIZE) $(DEBUG) -m68000 -fno-builtin -fno-common $(RELEASE_FLAGS)
RUNTIME_CPPFLAGS = -I../include -I. -Inetinclude -DCLIB2_HUNK_LISTS -DUSE_64_BIT_INTS -DCLIB3_BUILDING_RUNTIME
COMPILE_C = $(CC) $(CPPFLAGS) $(RUNTIME_CPPFLAGS) $(CFLAGS) $(NDK_CFLAGS) -MMD -MP -c "$<" -o "$@"

.PHONY: shared-objects sdk-support clean realclean

shared-objects: $(C_OBJECTS) $(UNIX_OBJECTS) $(MATH_OBJECTS) $(NET_OBJECTS) sdk-support

sdk-support: $(LIBDEBUG_OBJS)/libdebug.a $(LIBAMIGA_OBJS)/libamiga.a

$(LIBC_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C)

$(LIBUNIX_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C) -DUNIX_PATH_SEMANTICS

$(LIBM_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C) -msoft-float -DIEEE_FLOATING_POINT_SUPPORT

$(LIBNET_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C) -DSOCKET_SUPPORT -DUSERGROUP_SUPPORT

$(LIBDEBUG_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C)

$(LIBAMIGA_OBJS)/%.o: %.c
	$(call status,Compiling,$<)
	$(Q)$(COMPILE_C)

$(AMIGA_ASM_OBJECTS): $(LIBAMIGA_OBJS)/%.o: %.S
	$(call status,Assembling,$<)
	$(Q)$(CC) $(CPPFLAGS) $(RUNTIME_CPPFLAGS) $(CFLAGS) -c "$<" -o "$@"

$(LIBC_ASM_OBJECTS): $(LIBC_OBJS)/%.o: %.S
	$(call status,Assembling,$<)
	$(Q)$(CC) $(CPPFLAGS) $(RUNTIME_CPPFLAGS) $(CFLAGS) -c "$<" -o "$@"

$(C_OBJECTS): | $(LIBC_OBJS)
$(UNIX_OBJECTS): | $(LIBUNIX_OBJS)
$(MATH_OBJECTS): | $(LIBM_OBJS)
$(NET_OBJECTS): | $(LIBNET_OBJS)
$(DEBUG_OBJECTS): | $(LIBDEBUG_OBJS)
$(AMIGA_OBJECTS): | $(LIBAMIGA_OBJS)

$(LIBC_OBJS) $(LIBUNIX_OBJS) $(LIBM_OBJS) $(LIBNET_OBJS) $(LIBDEBUG_OBJS) $(LIBAMIGA_OBJS):
	$(Q)mkdir -p "$@"

$(OBJECTS): makefile ../shared/toolchain.mk

$(LIBDEBUG_OBJS)/libdebug.a: $(DEBUG_OBJECTS) objects.mk
	$(Q)rm -f "$@"
	$(call status,Archiving,$(notdir $@))
	$(Q)$(AR) rcs "$@" $(DEBUG_OBJECTS)

$(LIBAMIGA_OBJS)/libamiga.a: $(AMIGA_OBJECTS) objects.mk
	$(Q)rm -f "$@"
	$(call status,Archiving,$(notdir $@))
	$(Q)$(AR) rcs "$@" $(AMIGA_OBJECTS)

clean:
	$(Q)rm -rf ../obj/runtime ../obj/sdk_support

realclean: clean
	$(Q)rm -rf ../obj/small_data lib small_data small_data_020 small_data32 sdk_support \
		large_data_020 large_data nrcrt0.o nbcrt0.o nr32crt0.o nb32crt0.o ncrt0.o

-include $(patsubst %.o,%.d,$(filter-out $(ASM_OBJECTS),$(OBJECTS)))
