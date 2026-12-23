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

Vok is in Developer Preview (`0.y.z`). Its custom TLS 1.3/1.2 and X.509 verifier (`sdk/net/tls.vok`, `sdk/core/tlsengine.vok`), cryptography primitives (`sdk/core/crypto.vok`, `sdk/sys/crypto.vok`), and freestanding C library (`runtime/libc/`) are tested against RFC and NIST test vectors ([`tests/sdk/crypto/`](tests/sdk/crypto/), including [`tests/sdk/crypto/p256/SigVer.rsp`](tests/sdk/crypto/p256/SigVer.rsp), and [`tests/sdk/tls/`](tests/sdk/tls/)). Security defenses enforced by the compiler and toolchain include:

- **Raw memory authority & effects (`effects { raw }`):** raw memory and hardware operations in `vok/target` carry the `raw` effect and require caller `rawAuthority`; pure (`effects {}`) and restricted-import modules cannot call them.
- **Constant-time secrets (`Crypto.Secret<T>`, `Crypto.zeroize`, `Crypto.ctBarrier`):** the compiler rejects branches, memory indexing, and direct field reads on `Secret<T>`, wraps constant-time masks in an opaque LLVM register barrier, and emits volatile `memset` (`i1 true`) on `Secret<bytes>` drop and `Crypto.zeroize`.
- **Typed TLS trust separation:** `Tls.connectVerified` returns `VerifiedStream` while `Tls.connectUnchecked` returns `UnverifiedStream` requiring an explicit `trust()` check (`verify === 0`).
- **Bounded cooperative tasks (`Task.bounded`):** combines per-call `Memory.budgeted` (R011) with a cooperative loop-backedge CPU deadline check (R016) so memory exhaustion and infinite loops unwind only the bounded call.
- **Independent IR audit (`vok check --owners`):** checks emitted LLVM IR for RC/GC ownership defects (`freed-twice`, `freed-root`, `lent-root`, `never-dropped`) plus secret-branch, secret-index, and volatile-wipe invariants.
- **CI sanitizers and security suites:** CI (`ASan/UBSan C runtime smoke`) compiles 17 C runtime files under ASan/UBSan, exercises `base64`, `text`, and `census` boundaries under ASan/UBSan, and runs protocol, TLS, crypto, HTTP, libc, and security fuzz test suites (`tests/sdk/security/`).

However, Vok's TLS, cryptography, and libc **have not yet undergone an independent third-party security audit** or continuous external libFuzzer/AFL fuzzing. If you need externally audited TLS termination on untrusted public networks today, place a battle-tested proxy (such as nginx, Caddy, or Traefik) in front of Vok.

## Isolation model

The compiler, the LLVM backend and the native runtime run with the rights of their OS process. Do not run untrusted
code in a process that holds credentials or the data of several tenants. The isolation that Vok gives is per
process, and each part has one description:

- [Isolation](docs/internals/system.md#isolation): a tenant's process on Linux, in namespaces of its own, its folder as
  its root, with no capabilities and a seccomp filter.
- [Confinement](docs/internals/system.md#confinement): a process that runs untrusted content (a browser's renderer, an
  agent's command), kept to some files and, if asked, off the network, on Linux, macOS and Windows.
- [Resource limits](docs/internals/system.md#resource-limits): a child's memory, CPU and processes in a cgroup v2.
