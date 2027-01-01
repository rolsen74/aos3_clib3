# clib3 for AmigaOS 3

clib3 is a C runtime for 68k AmigaOS 3, based on Olaf Barthel’s clib2.

## Shared runtime

`make` builds `bin/clib3.library`. The client startup object and import
archive go under `obj/shared/`. Use the source headers in `include/`.
Put the AmigaOS 3 LLVM installation's `bin/` directory on `PATH`. The
build uses `aos3-clang`, `aos3-ld-hunk`, the prefixed LLVM archive tools,
GNU Make, and Python 3. It uses the SDK's `libgcc.a` for compiler helpers.
Set `LIBGCC` to use an archive from a different SDK. Copy `clib3.library`
into `LIBS:` on the Amiga and link clients with the import archive
from the same build.

`make install` copies the library to `/mnt/d/WinUAE_Share/clib3.library`.
Override `INSTALLDIR` or `INSTALLNAME` to change the destination.

Compile client objects and synchronous callbacks with the normal 68k
software floating-point calling convention. Applications can use A4.
For example, with AmigaOS 3 Clang and LLD installed:

```sh
shared=obj/shared
clang --target=m68k-unknown-amigaos3 -m68000 -fno-builtin -fuse-ld=lld \
    -nostdlib -Iinclude "$shared/clib3crt0.o" program.c \
    "$shared/libclib3-import.a" -lgcc -Wl,-e,_entry -o Program
```

Set `SHARED_UNIX=1` to select the Unix-path runtime or `SHARED_NET=1` to
include networking. The network profile requires `bsdsocket.library` V3 or
later at application startup. Use separate `OUTPUT` paths to keep builds
for different profiles. Each custom output path has its own `obj/`
subdirectory for the shared objects. Applications link through the import archive.

The shared runtime supports synchronous C applications and callbacks in
the initiating task. The shared profile disables automatic shell
detachment. Each application uses a relocated copy of the runtime's code
and data. Keep runtime calls in the application task and use the software
floating-point calling convention.
Provide `void clib3_configure(void)` to assign startup settings such as
`__get_default_stack_size` in the private runtime data. This hook runs
before C runtime initialization. Use it for setting options and callbacks.

Run `make clean` to remove build files from `bin/` and `obj/`.
Use `make V=1` to show the full build commands.

Run `make shared-test CLANG=/path/to/clang VAMOS=/path/to/vamos` to build
and run the 68000 smoke and C library tests.

`make libc-test` builds `obj/shared/CLib3Test` with `aos3-clang`.
In AmigaOS 3, install the matching `bin/clib3.library` into `LIBS:` and
run `CLib3Test` from a writable current directory. With no arguments it
checks the exported functions from `string.h`, `stdio.h`, and `stdlib.h`
and returns 0 on success or 20 on a failed check. The `string`, `stdio`,
and `stdlib` arguments run those groups separately. `ctermid` is checked
when built with `SHARED_UNIX=1`.

| Argument | Expected return code | Coverage |
| --- | --- | --- |
| `exit` | 5 | Run `atexit` handlers and destructors via `exit` |
| `_exit` | 6 | Terminate without running `atexit` handlers |
| `_Exit` | 7 | Terminate without running `atexit` handlers |
| `abort` | 20 | Terminate abnormally without running `atexit` handlers |
| `slab` | 0 | Enable the slab allocator and exercise its statistics and cleanup calls |
| `shell` | 0 | Run an AmigaDOS command through `system` and capture output through `popen` and `pclose` |

Use the `shell` case in a full AmigaOS guest with `PIPE:` available.
Successful normal runs print `atexit LIFO and destructor OK` during cleanup.

`shared/library.c` defines the Exec vector table. The C runtime entries
and their order are listed in `shared/exports.def`. Update
`CLIB3_ABI_REVISION` in `shared/version.h` when changing the vector layout.
Use `make sdk-support` to build the separate Amiga and debug helper archives. `MISMATCH_LIBDIR=/path/to/other/profile` adds an incompatible
resident-image check to `shared-test`.

## License

[BSD 3-Clause](LICENSE).
