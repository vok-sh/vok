---
description: "Threat model, language and compiler security guarantees, runtime TCB, cryptography hardening, and supply-chain verification."
---
# Security architecture

This document is the canonical description of Vok's security model, compiler and runtime defenses, Trusted Computing Base (TCB), and supply-chain verification. For vulnerability reporting, disclosure timelines, and release signing keys, see [`SECURITY.md`](https://github.com/vok-sh/vok/blob/main/SECURITY.md).

## Contents

1. [Threat model and trust boundaries](#threat-model-and-trust-boundaries)
2. [Language and compiler guarantees](#language-and-compiler-guarantees)
3. [Protocol, cryptography, and libc hardening](#protocol-cryptography-and-libc-hardening)
4. [Trusted computing base](#trusted-computing-base)
5. [Supply chain and source bootstrap](#supply-chain-and-source-bootstrap)
6. [OS isolation, confinement, and limits](#os-isolation-confinement-and-limits)

## Threat model and trust boundaries

The compiler, the LLVM backend, and the native runtime run with the rights of their OS process. Never run untrusted code in a process that holds credentials or data for multiple tenants.

Vok separates security into two layers:

- **In-process safety:** language types, package permissions, constant-time barriers, bounded memory views, per-task resource budgets, and independent LLVM IR verification prevent memory corruption, ambient authority leaks, side channels, and single-request denial of service inside a Vok program.
- **Process-level isolation:** untrusted workloads (tenant programs, browser renderers, agent shell commands, third-party C/JS/Python code) are confined at the OS boundary with namespaces, Landlock/SBPL/Low-integrity confinement, seccomp-BPF, and cgroup v2 resource limits ([System isolation](system.md#isolation)).

## Language and compiler guarantees

Vok enforces four orthogonal compiler and runtime mechanisms instead of layering separate external linters or sanitizers:

| Axis | Responsibility | Mechanism |
| --- | --- | --- |
| **1. Effects and permissions** | Restrict what external capabilities a package can touch | `vok.json` `permissions` (`pure`, `io`, `ffi`/`gpu`) gating `vok/native`, `vok/target`, I/O, and console output |
| **2. Lifetimes and typestate** | Prevent resource leaks and protocol state bypasses | CFG-accurate `W_UNDISPOSED` / `using` disposal (`--deny-warnings` in strict builds) and sealed `TrustPolicy` (`Verified` vs `Unchecked`) in TLS |
| **3. Constant-time information flow** | Prevent secret-dependent timing leaks and memory residue | `Crypto.Secret<T>`, `Crypto.ctBarrier`, unique-ownership `Crypto.secretBytes`, and volatile zeroize on `dispose()` and drop |
| **4. Execution and IR boundaries** | Bound runaway requests and independently audit codegen | Per-task `Memory.budgeted` (`R011`) and `Task.bounded` (`R016`) plus `vok check --owners` LLVM IR verification |

### Effects and package permissions

A package reaches the filesystem, network, console output, C libraries, and raw memory (`vok/native`, `vok/target`) only when its `vok.json` declares the required permission (`vok get` displays permissions before install; see [Packages](../guides/packages.md)). The compiler enforces permissions across direct calls, console builtins, and closures returned by non-pure modules, and blocks ungranted dependencies from calling or re-exporting `vok/native` or `vok/target` symbols.

### Resource disposal and protocol typestate

The checker performs control-flow-sensitive disposal analysis (`W_UNDISPOSED`) so resources that escape a branch without `dispose()` or `using` are diagnosed (and fail the build under `--deny-warnings`). In the TLS engine (`sdk/core/tlsengine.vok`), certificate verification policy is represented by the sealed `TrustPolicy` enum (`TrustPolicy.Verified` by default; `TrustPolicy.Unchecked` only via explicit `engineClientUnchecked`) rather than a mutable boolean flag.

### Constant-time secrets and zeroization

- `Crypto.Secret<T>` rejects secret-dependent branches (`if`/`while`/`switch`), memory indexing (`table[secret]`), and direct `._value` reads at compile time.
- Constant-time primitives emit an inline optimization barrier (`Crypto.ctBarrier`) so LLVM cannot fold secret arithmetic into conditional branches.
- `Crypto.secretBytes` copies input into a uniquely owned allocation so copy-on-write sharing cannot leave key material in unzeroized buffers, and `Secret<bytes>` automatically runs a volatile `memset` (`i1 true`) on `dispose()` and on drop.
- The TLS engine (`sdk/core/tlsengine.vok`) holds the secret of its key share, its handshake and master secrets and both traffic secrets as `Secret<bytes>`, so an engine that is dropped in the middle of a handshake leaves none of them in memory.
- The TLS stream layer (`runtime/tls.vok`, `runtime/tlstrust.c`) volatile-zeroizes server private key PEM buffers, decrypted plaintext buffers (on release, error, and buffer growth), and handshake entropy buffers before freeing.

### Execution budgets and independent IR verification

- **Memory budgets (`R011`):** `Memory.budgeted` and `Task.bounded` cap per-task heap and buffer growth so one oversized input faults only its own task.
- **Cooperative CPU deadlines (`R016`):** `Task.bounded` and `VOK_HELD_END_MS` check `while` loops, outer and call-containing `for` loops, and tight innermost `for` loops (every 65,536 steps) so one runaway request terminates without starving sibling tasks.
- **Independent IR verification (`vok check --owners`):** `tools/cli/owners.vok` parses emitted LLVM IR independently of the code generator and verifies four ownership invariants (`freed-twice`, `freed-root`, `lent-root`, `never-dropped`), six constant-time and secret-hygiene invariants (`secret-branch`, `secret-div`, `secret-shift`, `secret-index`, `secret-call`, `secret-wipe`), and pure-module raw-memory exclusion (`raw-memory` via `verifyPure`).

## Protocol, cryptography, and libc hardening

Vok's TLS 1.3/1.2 and X.509 verifier (`sdk/net/tls.vok`, `sdk/core/tlsengine.vok`), cryptographic primitives (`sdk/core/crypto.vok`, `sdk/sys/crypto.vok`), and freestanding C library (`runtime/libc/`) are tested against RFC and NIST vectors (`tests/sdk/crypto/`, including `tests/sdk/crypto/p256/SigVer.rsp`, and `tests/sdk/tls/`) and deterministic fuzz suites (`tests/sdk/fuzz/`).

- **TLS:** enforces handshake message order, extension uniqueness, 64 KiB handshake message cap, 30 s handshake deadline (`HANDSHAKE_MS`), close-notify shutdown deadline (`CLOSE_NOTIFY_MS`), key rotation before 2^24 AES-GCM records, and single-label RFC 6125 wildcard matching.
- **HTTP and QUIC:** HTTP/1.1 rejects request-smuggling framing (bare CR/LF, duplicate or conflicting `Content-Length` and `Transfer-Encoding`, non-`chunked` TE), normalizes leading slashes in directory redirects, and enforces a cumulative Slowloris deadline (1 minute plus 1 second per KiB). HTTP/2 caps incomplete request bodies at 64 MiB. QUIC enforces RFC 9000 3x amplification limits, replay protection, and unauthorized migration drops.
- **Freestanding libc:** the allocator (`runtime/libc/memory.vok`) seeds a per-process random cookie via `getrandom`, verifies keyed header tags and `IN_USE` flags on `free()`/`realloc()` (aborting immediately on corruption or double-free), and protects free lists with Safe-Linking. The DNS resolver (`runtime/libc/net.vok`) rejects RFC 1035/6891 reserved label bits and verifies that replies match the sent Question section (`QDCOUNT === 1`, QNAME, QTYPE, QCLASS).
- **Parsers and embedded VM:** format, text, archive, image, ISO, and SQL parsers enforce overflow-safe dimension checks, depth limits, chain bounds, and allocation caps. VokDB routes `set_config('session_authorization'|'role', ...)` and every `SET ROLE` / `SET SESSION AUTHORIZATION` form through one privilege gate (`Conn.setRole`) and masks `pg_user_mapping`, `pg_user_mappings`, and `pg_foreign_server` option credentials by role ownership. The JS/Python/Wasm VM enforces the heap limit its host sets (`--max-old-space-size`, `Realm.limitHeap`; none by default), and confined browser renderers keep `memfd_create` blocked in seccomp while executing web scripts JIT-free.

> **Independent audit status:** Vok is in Developer Preview (`0.y.z`). Its custom TLS, cryptography, and freestanding libc have **not yet undergone an independent third-party security audit** or continuous external libFuzzer/AFL fuzzing. On untrusted public networks requiring externally audited TLS termination, place a hardened reverse proxy (such as nginx, Caddy, or Traefik) in front of Vok.

## Trusted computing base

Vok minimizes raw memory and C code by keeping low-level operations in a narrow floor:

- **Memory-safe Vok runtime (`runtime/*.vok`, `runtime/libc/`):** the allocator (`memory.vok`), precise non-moving GC (`heap.vok`, `value.vok`), handle table (`resources.vok`), fault census (`census.vok`), record/replay and input observation (`replay.vok`), TLS stream/credential/alias layer (`tls.vok`), profiler (`profile.vok`), live-reload host (`live.vok`, `state.vok`), `io_uring` driver (`uring.vok`), and freestanding static Linux C library (`runtime/libc/`) are written in Vok.
- **Minimal C runtime floor (`runtime/*.c`):** `runtime/base64.c`, `runtime/text.c`, `runtime/census.c`, `runtime/replay.c`, and `runtime/tls.c` have been removed. Only OS/ABI integration (`io.c`, `fs.c`, `system.c`, `task.c`, `process.c`, `isolate.c`, `win32.c`, `tlstrust.c`, CPython/N-API/native bridges, and SIMD kernels) remains in C, and is compiled in CI under ASan, UBSan, and `VOK_RUNTIME_CHECKS=1` (trapping immediately on undefined behavior).
- **Bounded memory views (`vok/layout`):** binary decoders, graphics, windowing, browser, hardware, and VM layers use bounds-checked `vok/layout` views instead of raw `vok/target` pointers across `browser/`, `fs/`, `hw/`, `vm/`, `sdk/graphics/`, `sdk/wayland/`, and `sdk/window/`. Native font and graphics FFI has been replaced by pure Vok OpenType and rasterizer modules (`sdk/graphics/opentype.vok`, `sdk/graphics/raster.vok`).

## Supply chain and source bootstrap

- **Fast daily bootstrap and optional source-only verification:** daily builds use the compressed LLVM IR seeds in `bootstrap/` (`compiler.ll.xz` and `runtime.ll.xz`), verified against `bootstrap/SHA256SUMS` before use. To build and verify from source without trusting either `.ll.xz` file, run:
  ```sh
  bin/vok bootstrap --from-stage0
  ```
  This compiles the zero-dependency C99 transpiler in [`bootstrap/stage0/`](https://github.com/vok-sh/vok/blob/main/bootstrap/stage0/README.md) (`rt.h`, `stage0.c`, `host.c`), emits `stage1.ll` and `runtime1.ll` directly from source, links `stage2`, and requires byte-for-byte identical IR between `stage1` and `stage2`. See [`bootstrap/README.md`](https://github.com/vok-sh/vok/blob/main/bootstrap/README.md) for side-by-side comparison against the seed build and `--verify-with`. Remaining trusted inputs on `--from-stage0` are the system C99 compiler, `clang`/LLVM, the host C library, and the OS kernel.
- **Packages and releases:** `vok get --frozen` checks downloaded packages against the transparency log (`sum.log`). Official release catalogs are signed with Ed25519 (with an offline recovery key) and reject version downgrades ([`SECURITY.md`](https://github.com/vok-sh/vok/blob/main/SECURITY.md#release-signing-keys)).
- **CI gates:** GitHub Actions pin every action by commit SHA, run `--from-stage0` fixed-point verification against the seed build, compile runtime C under ASan/UBSan, run independent IR verification (`vok check --owners`) on security-critical crypto, TLS, HTTP, and security test modules, and run TLS, crypto, HTTP, libc, security, and deterministic fuzz suites (`tests/sdk/fuzz/`) under `VOK_RUNTIME_CHECKS=1`.

## OS isolation, confinement, and limits

Process-level boundaries are defined once in their owning documents:

- **Tenant isolation:** Linux user/mount/network/PID namespaces, `pivot_root`, dropped capabilities, and fail-closed seccomp-BPF (`SECCOMP_RET_KILL_PROCESS` on architecture mismatch; blocks `io_uring`, `userfaultfd`, `bpf`, `ptrace`, `clone3`, and `memfd_create`) — see [System: Isolation](system.md#isolation).
- **Confinement:** allowlisted read/write paths and optional network cutoff on Linux (Landlock, fail-closed unless `VOK_CONFINE_STRICT=0`), macOS (SBPL read and write allowlists), and Windows (Low integrity write confinement; fails closed with status 71 if read or network confinement is requested without `VOK_CONFINE_STRICT=0`) — see [System: Confinement](system.md#confinement).
- **Resource limits:** per-child cgroup v2 memory, CPU, and process limits entered before child confinement — see [System: Resource limits](system.md#resource-limits).
- **Agent workspace isolation:** places, conversation scope, file tools, and approvals — see [Agent isolation](agent-isolation.md).
