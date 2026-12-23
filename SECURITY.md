# Security Policy

## Reporting a Vulnerability

Report security vulnerabilities in this repository or its published toolchain privately via [GitHub Security Advisories](https://github.com/vok-sh/vok/security/advisories/new) ("Report a vulnerability"). **Never open a public GitHub issue for a security vulnerability.**

Please include:

1. The toolchain version (`vok version` or commit hash) and target platform (`uname -a`).
2. A minimal reproduction program, request trace, or configuration.
3. The observed impact and affected package (`runtime/`, `sdk/`, `app/`, `model/`, etc.).

### Response SLA

1. **Acknowledgment:** within 3 business days of receipt.
2. **Triage & Reproduction:** within 7 business days, confirming severity and scope.
3. **Remediation & Coordinated Disclosure:** we develop and verify the fix, publish a signed release and security advisory, and credit the reporter (unless anonymity is requested). Please allow up to 90 days or until the patch release is published before public disclosure.

## Scope

- **In scope:** this repository (`compiler`, `runtime`, `sdk`, `ai`, `db`, `fs`, `storage`, `app`, `browser`, `vm`, `hw`, `model`, `tools`), released toolchains, `vok.sh/install`, and `vok.sh`.
- **Out of scope:** volumetric denial-of-service against hosted services, social engineering, and automated scanner output without a demonstrable exploit path.

## Release signing key

Official releases published at `https://vok.sh/api/releases` (and detached hex Ed25519 signature at `https://vok.sh/api/releases.sig`) are signed with Ed25519. Two keys are trusted. The first signs every release:

- **Key ID:** `gizstack-linux-m0-20261012` *(pre-rename key identifier; same pinned key)*
- **Public key (raw hex):** `77070aaa6d17e80f1609c7316476b2af2b732734df966bf02da2991b8521cc13`
- **Public key (PEM / SubjectPublicKeyInfo):**
  ```text
  -----BEGIN PUBLIC KEY-----
  MCowBQYDK2VwAyEAdwcKqm0X6A8WCccxZHayrytzJzTflmvwLaKZG4UhzBM=
  -----END PUBLIC KEY-----
  ```

The second is a recovery key, kept offline. It signs only if the first key is lost, and the release that it signs stops trusting the first:

- **Key ID:** `vok-recovery-20261223`
- **Public key (raw hex):** `76a877232273451c3a0de2266cade3ad8403c4503cddcc849faa28d9090f567f`

`vok upgrade` refuses a catalog whose newest release is older than the installed one.

Verify the live release catalog independently with OpenSSL 3 + `xxd` before running any downloaded binary:

```sh
cat <<'EOF' > vok-release.pub.pem
-----BEGIN PUBLIC KEY-----
MCowBQYDK2VwAyEAdwcKqm0X6A8WCccxZHayrytzJzTflmvwLaKZG4UhzBM=
-----END PUBLIC KEY-----
EOF
curl -fsSL https://vok.sh/api/releases -o releases.json
# Decode the hex signature (`xxd` is in the `xxd` package on Debian/Ubuntu; or use `python3 -c "import sys; sys.stdout.buffer.write(bytes.fromhex(sys.stdin.read().strip()))"`):
curl -fsSL https://vok.sh/api/releases.sig | tr -d '[:space:]' | xxd -r -p > releases.sig
openssl pkeyutl -verify -pubin -inkey vok-release.pub.pem -rawin -in releases.json -sigfile releases.sig
```

## Bootstrap and supply-chain verification

Daily builds use the compressed LLVM IR seeds in `bootstrap/` (`compiler.ll.xz` and `runtime.ll.xz`), verified against `bootstrap/SHA256SUMS` before use. To build and verify without trusting either `.ll.xz` file, run:

```sh
bin/vok bootstrap --from-stage0
```

This compiles the zero-dependency C99 transpiler in [`bootstrap/stage0/`](bootstrap/stage0/README.md) (`rt.h`, `stage0.c`, `host.c`, ~4,160 lines total) with a system C99 compiler, emits both `vok.ll` and `runtime.ll` directly from source, links `stage2`, and requires `stage1` and `stage2` to produce byte-for-byte identical IR for both files. See [`bootstrap/README.md`](bootstrap/README.md) for side-by-side comparison commands against the seed bootstrap and `--verify-with`.

Remaining trusted inputs on the `--from-stage0` path are the system C99 compiler, `clang`/LLVM, the host C library, and the OS kernel.

## Cryptographic and runtime hardening status

Vok is in Developer Preview (`0.y.z`). Its custom TLS 1.3/1.2 and X.509 verifier (`sdk/net/tls.vok`, `sdk/core/tlsengine.vok`), cryptography primitives (`sdk/core/crypto.vok`, `sdk/sys/crypto.vok`), and freestanding C library (`runtime/libc/`) are tested against RFC and NIST test vectors ([`tests/sdk/crypto/`](tests/sdk/crypto/), including [`tests/sdk/crypto/p256/SigVer.rsp`](tests/sdk/crypto/p256/SigVer.rsp), and [`tests/sdk/tls/`](tests/sdk/tls/)). Security defenses enforced by the compiler, runtime, and toolchain include:

- **Package permissions and supply chain:** a package reaches the system, console output, C code, and raw memory (`vok/native`, `vok/target`) only with the permissions that its `vok.json` declares, and `vok get` displays them. The compiler checks inferred effects on direct calls, console builtins, and closures returned by non-pure modules, and blocks ungranted dependencies from calling or re-exporting `vok/native` or `vok/target` symbols ([packages guide](docs/guides/packages.md)). `vok get --frozen` verifies downloaded packages against the transparency log (`sum.log`), and `vok upgrade` refuses catalog downgrades.
- **Secrets and key hygiene:** `Crypto.Secret<T>` rejects secret-dependent branches and memory indexing at compile time, and `Secret<bytes>` automatically volatile-zeroizes its buffer on `dispose()` and on drop. `Crypto.secretBytes` copies into a single uniquely owned allocation so growth never leaves key prefixes in freed blocks, and `Crypto.zeroize` overwrites buffers with a write the optimizer keeps. The TLS stream layer (`runtime/tls.vok`, `runtime/tlstrust.c`) volatile-zeroizes server private key PEMs, decrypted plaintext buffers (on release, error, and buffer growth), and handshake RNG buffers before freeing.
- **Protocol and DoS limits:** HTTP/1.1 rejects request-smuggling framing (bare CR/LF, duplicate or conflicting `Content-Length` and `Transfer-Encoding`, non-`chunked` TE) and enforces a cumulative Slowloris deadline (1 minute plus 1 second per KiB); HTTP/2 caps incomplete bodies at 64 MiB; QUIC enforces RFC 9000 3x amplification limits, replay protection, and unauthorized migration drops; TLS shutdown enforces a close-notify deadline (`CLOSE_NOTIFY_MS`). Cooperative CPU deadlines (R016, `Task.bounded` / `VOK_HELD_END_MS`) check `while` loops, outer and call-containing `for` loops, and tight innermost `for` loops (every 65,536 steps) so one request ends alone without starving the server, matching memory limits (`Memory.budgeted` / `Task.bounded`, R011). The JS/Python/Wasm VM enforces heap limits (`S_HEAP_LIMIT`) on script-controlled allocations.
- **Freestanding libc, DNS, and parser hardening:** the freestanding allocator (`runtime/libc/memory.vok`) seeds a per-process random cookie via `getrandom`, verifies keyed header integrity tags and `IN_USE` flags on `free()`/`realloc()` (aborting immediately on corruption or double-free), and protects free lists with Safe-Linking. The freestanding DNS resolver (`runtime/libc/net.vok`) rejects RFC 1035/6891 reserved label bits and verifies that replies match the sent Question section (`QDCOUNT === 1`, QNAME, QTYPE, QCLASS). Format, text, and SQL parsers enforce depth, chain, and allocation bounds and are exercised by the deterministic fuzz harness (`tests/sdk/fuzz/`).
- **Reduced C and raw-memory TCB:** `runtime/base64.c`, `runtime/text.c`, `runtime/census.c`, and the TLS stream/session/credential frontline (`runtime/tls.c`) have been moved into Vok (`runtime/census.vok`, `runtime/tls.vok`, leaving only the minimal platform-trust bridge in `runtime/tlstrust.c`), native font and graphics FFI has been replaced by a pure Vok OpenType parser and software rasterizer (`sdk/graphics/opentype.vok`, `sdk/graphics/raster.vok`), and bounded `vok/layout` views replace raw `vok/target` pointers across `fs/`, `hw/`, `vm/`, `browser/`, `sdk/graphics/`, `sdk/wayland/`, and `sdk/window/`. Confined browser renderers keep `memfd_create` blocked in seccomp and run web scripts JIT-free.
- **Build and CI verification:** `vok check --owners` audits emitted LLVM IR for ownership defects and for branches or indexes on `Crypto.ctBarrier` / `Secret<T>` values. CI pins GitHub Actions to commit SHAs, builds the compiler from C99 source alone (`--from-stage0`) and compares it byte for byte with the seed build, compiles the C runtime under ASan and UBSan, and runs protocol, TLS, crypto, HTTP, libc, and malformed-input suites on a runtime that traps on undefined behavior (`VOK_RUNTIME_CHECKS=1`).

However, Vok's TLS, cryptography, and libc **have not yet undergone an independent third-party security audit** or continuous external libFuzzer/AFL fuzzing. If you need externally audited TLS termination on untrusted public networks today, place a battle-tested proxy (such as nginx, Caddy, or Traefik) in front of Vok.

## Isolation model

The compiler, the LLVM backend and the native runtime run with the rights of their OS process. Do not run untrusted
code in a process that holds credentials or the data of several tenants. The isolation that Vok gives is per
process, and each part has one description:

- [Isolation](docs/internals/system.md#isolation): a tenant's process on Linux, in namespaces of its own, its folder as
  its root, with no capabilities and a fail-closed seccomp filter (`SECCOMP_RET_KILL_PROCESS` on architecture mismatch,
  blocking `io_uring`, `userfaultfd`, `bpf`, `ptrace`, and `clone3`).
- [Confinement](docs/internals/system.md#confinement): a process that runs untrusted content (a browser's renderer, an
  agent's command), kept to allowed read/write paths and, if asked, off the network, on Linux (Landlock, fail-closed
  unless `VOK_CONFINE_STRICT=0`), macOS (SBPL read and write allowlists), and Windows (Low integrity write confinement).
- [Resource limits](docs/internals/system.md#resource-limits): a child's memory, CPU and processes in a cgroup v2.
