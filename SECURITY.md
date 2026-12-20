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

Official releases published at `https://vok.sh/api/releases` and `https://vok.sh/api/releases.sig` are signed with Ed25519:

- **Key ID:** `gizstack-linux-m0-20261012`
- **Public key (hex):** `77070aaa6d17e80f1609c7316476b2af2b732734df966bf02da2991b8521cc13`

## Cryptographic and runtime hardening status

Vok is in Developer Preview (`0.y.z`). Its custom TLS 1.3/1.2 and X.509 verifier (`sdk/net/tls.vok`), cryptography primitives (`sdk/net/crypto.vok`), and freestanding C library (`runtime/libc/`) are tested against RFC and NIST test vectors (including NIST `SigVer.rsp`), but **have not yet undergone an independent third-party security audit**, and `vok test` does not yet run ASan/UBSan/TSan builds. If you need externally audited TLS termination on untrusted public networks today, place a battle-tested proxy (such as nginx, Caddy, or Traefik) in front of Vok.

## Isolation model

The compiler, the LLVM backend and the native runtime run with the rights of their OS process. Do not run untrusted
code in a process that holds credentials or the data of several tenants. The isolation that Vok gives is per
process, and each part has one description:

- [Isolation](docs/internals/system.md#isolation): a tenant's process on Linux, in namespaces of its own, its folder as
  its root, with no capabilities and a seccomp filter.
- [Confinement](docs/internals/system.md#confinement): a process that runs untrusted content (a browser's renderer, an
  agent's command), kept to some files and, if asked, off the network, on Linux, macOS and Windows.
- [Resource limits](docs/internals/system.md#resource-limits): a child's memory, CPU and processes in a cgroup v2.
