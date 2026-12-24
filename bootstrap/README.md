# Verify the compiler bootstrap

Use the [build prerequisites](../CONTRIBUTING.md#build-and-test). Start in the repository root.
The launcher checks both compressed LLVM IR files against [SHA256SUMS](SHA256SUMS)
before it uses them. Compare that file with a revision you trust. The `seed` command
updates it together with the compressed files.

```sh
(cd bootstrap && sha256sum -c SHA256SUMS)  # macOS: shasum -a 256 -c SHA256SUMS
xz -t bootstrap/*.ll.xz
```

The compressed seeds decompress to ~43.5 MiB (`compiler.ll`) and ~30.9 MiB (`runtime.ll`) of textual LLVM IR, so human
line-by-line review of the seeds is not practical; use `--verify-with` below for diverse double-compiling against an
independent compiler build.

Run `bin/vok bootstrap`. The launcher links the seed compiler with the host section of the
runtime seed. The seed compiles the source in `compiler/`. That compiler rebuilds itself and
generates the runtime from source. The launcher compares the compiler IR from stages one and two.
If they differ, it builds a third stage and requires stages two and three to match byte for byte.
The successful build reports `bootstrap: fixed point`.

## Source-only bootstrap (`--from-stage0`)

To bootstrap without reading `bootstrap/compiler.ll.xz` or `bootstrap/runtime.ll.xz`, run:

```sh
bin/vok bootstrap --from-stage0
```

This builds the zero-dependency C99 Stage-0 transpiler in [bootstrap/stage0/](stage0/README.md),
transpiles `compiler/package.json` to `stage1.c`, compiles `stage1` with a system C99 compiler,
emits the IR of the compiler and of its runtime directly from source, links `stage2`, and requires `stage1`
and `stage2` to produce byte-for-byte identical IR for both files.

A bootstrap leaves `vok.ir` in its build folder. Its last line is the SHA-256 of the compiler's IR followed by the
runtime's IR, and its other lines are the digests that name the compiler for what it builds.

To confirm that the source-only bootstrap and the fast `.ll.xz` bootstrap agree byte-for-byte:

```sh
VOK_BUILD="$PWD/build/verify-seed" bin/vok bootstrap
VOK_BUILD="$PWD/build/verify-stage0" bin/vok bootstrap --from-stage0
cmp build/verify-seed/vok.ir build/verify-stage0/vok.ir
```

## Check with another compiler

After the normal bootstrap, run `bin/vok bootstrap --verify-with /path/to/trusted/compiler`.
Use a compatible compiler executable built independently of these seeds. The second compiler must
support the package and runtime emit options. The check builds the compiler and runtime
from source twice in a temporary directory and compares both final IR files against the normal bootstrap. It never
installs the result.
Record the revision, SDK mode, host, LLVM version and provenance of the second compiler.
Using another copy of the same compiler tests repeatability only. A match still relies on the
trusted compiler, host tools and source review. It does not establish the safety of the program.

For a second build on the same host, use the same checkout, LLVM tools and SDK mode.

```sh
VOK_BUILD="$PWD/build/verify-a" bin/vok bootstrap
VOK_BUILD="$PWD/build/verify-b" bin/vok bootstrap
cmp build/verify-a/vok.ir build/verify-b/vok.ir
```

Full clones use Git objects named by `compiler/sdk.pin`. Shallow clones and source archives
use the SDK sources in the checkout. Use `VOK_COMPILER_SDK=current` in a full clone to compare
it with a shallow clone. This checks reproducibility of the generated IR. It does not establish
independent trust in the seed or require the final native executables to be byte-identical.
