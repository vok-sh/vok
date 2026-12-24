# Vok Stage-0 Source Bootstrap

This folder contains a small, zero-dependency C99 bootstrap transpiler that builds the
Vok compiler and runtime IR directly from source without reading `bootstrap/compiler.ll.xz`
or `bootstrap/runtime.ll.xz`.

## Files

- `rt.h` (~370 lines): Minimal C99 value runtime (`vok_bytes`, copy-on-write `Vec<T>`,
  slice views, wrapping integer arithmetic, bit helpers, `_read_u64`, and portable
  FIPS 180-4 SHA-256).
- `stage0.c` (~3,300 lines): Pure C99 transpiler that reads `compiler/package.json`
  and emits a single readable C99 file (`stage1.c`) covering the subset used by `compiler/`.
- `host.c` (~490 lines): Minimal C99 driver that implements `vok_sdk_module_*`, supports
  `--sdk-bundle` or `--sdk-manifest`/`--sdk-pin`, packs `VOK-PACKAGE-1` and `VOK-TOOL-1`
  requests, invokes `vok_compiler_compile`, and writes LLVM IR.

## Trust chain

```text
cc (system C99 compiler)
  -> bootstrap/stage0/stage0.c      (human-auditable C99, zero external deps)
  -> stage0 compiler/package.json   -> stage1.c
  -> cc stage1.c host.c -lm         -> stage1
  -> stage1 --emit-llvm-package     -> stage1.ll   (matches stage2.ll byte-for-byte)
  -> stage1 --emit-runtime-package  -> runtime1.ll (matches the runtime IR of stage2 byte-for-byte)
  -> clang link                     -> stage2
  -> stage2                         -> stage2.ll, runtime.ll (fixed point check)
```

The default `bin/vok bootstrap` keeps the compressed `.ll.xz` seeds for fast daily builds.
`bin/vok bootstrap --from-stage0` runs the source-only chain above and requires `stage1`
and `stage2` to produce identical IR for both the compiler and the runtime package.

## Recommended command

```sh
bin/vok bootstrap --from-stage0
```

## Manual run

With the working-tree SDK (matches `VOK_COMPILER_SDK=current` when `sdk/` matches
`compiler/sdk.pin`; use `--sdk-bundle` with pinned git blobs when `sdk/` has moved ahead
of `compiler/sdk.pin`):

```sh
mkdir -p build/stage0
cc -std=c99 -O1 -Wall -Wextra bootstrap/stage0/stage0.c -o build/stage0/stage0
build/stage0/stage0 compiler/package.json -o build/stage0/stage1.c
cc -std=c99 -O1 -Ibootstrap/stage0 -c build/stage0/stage1.c -o build/stage0/stage1.o
cc -std=c99 -O1 -Ibootstrap/stage0 bootstrap/stage0/host.c build/stage0/stage1.o -lm -o build/stage0/stage1
build/stage0/stage1 --emit-llvm-package compiler/package.json \
  --sdk-manifest sdk/package.json --sdk-pin compiler/sdk.pin -o build/stage0/vok.ll
build/stage0/stage1 --emit-runtime-package x86_64-linux runtime/compiler.json \
  --sdk-manifest sdk/package.json -o build/stage0/runtime.ll
```

## Limitations

- `stage0.c` targets the language subset used by `compiler/` (no classes, interfaces,
  enums, async/await, or generic functions). If `compiler/` starts using a new syntax
  form, `stage0.c` must be updated together with it.
- The generated `stage1` relies on the system C compiler and libc to produce the
  initial executable; `stage2` and the final compiler binary are standard Vok builds.
- `host.c` allocates bounded virtual buffers (`ws_words = 256M`, `out_words = 64M`),
  demand-paged by the OS.
