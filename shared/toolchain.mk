CLANG ?= aos3-clang
CC = $(CLANG) --no-default-config
# Amiga NDK strings use unsigned char, while the C API uses char.
NDK_CFLAGS = -Wno-pointer-sign
LD = aos3-ld-hunk
AR = aos3-llvm-ar
RANLIB = aos3-llvm-ranlib

ifeq ($(V),1)
Q :=
status =
else
Q := @
status = @printf '  %-10s %s\n' "$(1)" "$(2)"
MAKEFLAGS += --no-print-directory
endif
