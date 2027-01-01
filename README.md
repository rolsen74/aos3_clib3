# clib3 for AmigaOS 3

clib3 is a C runtime for 68k AmigaOS 3, based on Olaf Barthel’s clib2.

## Build

With `m68k-amigaos-gcc`, its binutils, and AmigaOS NDK headers installed,
run:

```sh
make -j1
```

The build writes libraries and startup objects to `src/lib/`. Public headers are in `include/`.
Link with `-lm` for floating-point support. Use `HUNK_LISTS=0` with
legacy linkers that generate startup lists from stabs records.

## License

[BSD 3-Clause](LICENSE).

## Shared runtime

`make shared` builds a native AmigaOS 3 `clib3.library`, startup object,
import archive, and matching headers in `bin/`. The build uses
Amiga GCC and GNU binutils with the `amiga_bss` linker emulation,
GNU Make 4.3 or later, and Python 3. Use `CC`, `LD`, `NM`, `AR`,
`LD_SCRIPT`, and `LIBGCC` to select tools, the GNU linker script, and
the compiler helper archive if they are installed outside the defaults. Copy `clib3.library` into
`LIBS:` on the Amiga. Keep the import archive and installed library from
the same build.

Compile all client objects and any synchronous callbacks with
`-ffixed-a4` and the normal 68k software floating-point calling convention.
For example, with AmigaOS 3 Clang and LLD installed:

```sh
shared=bin
clang --target=m68k-unknown-amigaos3 -m68000 -ffixed-a4 -fno-builtin -fuse-ld=lld \
    -nostdlib -I"$shared/include" "$shared/clib3crt0.o" program.c \
    "$shared/libclib3-import.a" -lgcc -Wl,-e,_entry -o Program
```

Set `SHARED_UNIX=1` to select the Unix-path runtime or `SHARED_NET=1` to
include networking. The network profile requires `bsdsocket.library` V3 or
later at application startup. Use separate `OUTPUT` paths to keep builds
for different profiles. The default `make` still produces the static archives.

The shared runtime supports synchronous C applications and callbacks in
the initiating task. The shared profile disables automatic shell
detachment. Keep runtime calls in the application task. Client code
that uses small-data or hardware floating-point calling conventions, or
depends on detached or interrupt entry points needs the static runtime.
Provide `void clib3_configure(void)` to assign startup settings such as
`__get_default_stack_size` in the private runtime data. This hook runs
before C runtime initialization. Use it for setting options and callbacks.

Run `make -C shared clean` to remove the shared build files from `bin/`.

Run `make shared-test CLANG=/path/to/clang VAMOS=/path/to/vamos` to build
and run the 68000 smoke tests.

`exports.txt` lists the generated C and profile imports. The SDK's
supplemental Amiga and debug helper archives remain separate static
archives. `MISMATCH_LIBDIR=/path/to/other/profile` adds an incompatible
resident-image check to `shared-test`.
