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
