# Security Policy

## Supported Versions

Vok is in Developer Preview (`0.y.z`). Security fixes are published on the latest `0.y.z` release only.

| Version | Supported |
| --- | --- |
| Latest `0.y.z` | Yes |
| Older `0.y.z` | No — upgrade with `vok upgrade` |

## Reporting a Vulnerability

Report security vulnerabilities in this repository or its published toolchain privately through [GitHub Security Advisories](https://github.com/vok-sh/vok/security/advisories/new) ("Report a vulnerability"). **Never open a public GitHub issue for a security vulnerability.**

Include:

1. The toolchain version (`vok version` or commit hash) and target platform (`uname -a`).
2. A minimal reproduction program, request trace, or configuration.
3. The observed impact and affected package (`compiler/`, `runtime/`, `sdk/`, `app/`, `db/`, `vm/`, `model/`, etc.).

### Coordinated Disclosure SLA

1. **Acknowledgment:** within 3 business days of receipt.
2. **Triage and reproduction:** within 7 business days, confirming severity and scope.
3. **Remediation and disclosure:** we develop and verify a fix, publish a signed release and security advisory, and credit the reporter unless anonymity is requested. Please allow up to 90 days or until the patched release is published before public disclosure.

## Scope

- **In scope:** this repository (`compiler`, `runtime`, `sdk`, `ai`, `db`, `fs`, `storage`, `app`, `browser`, `vm`, `hw`, `model`, `tools`), released toolchains, `vok.sh/install`, and `vok.sh`.
- **Out of scope:** volumetric denial-of-service against hosted services, social engineering, and automated scanner output without a demonstrable exploit path.

## Release Signing Keys

Official releases at `https://vok.sh/api/releases` (and detached hex Ed25519 signature at `https://vok.sh/api/releases.sig`) are signed with Ed25519. Installed toolchains trust two keys.

The primary key signs every release:

- **Key ID:** `gizstack-linux-m0-20261012` *(pre-rename key identifier; same pinned key)*
- **Public key (raw hex):** `77070aaa6d17e80f1609c7316476b2af2b732734df966bf02da2991b8521cc13`
- **Public key (PEM / SubjectPublicKeyInfo):**
  ```text
  -----BEGIN PUBLIC KEY-----
  MCowBQYDK2VwAyEAdwcKqm0X6A8WCccxZHayrytzJzTflmvwLaKZG4UhzBM=
  -----END PUBLIC KEY-----
  ```

The offline recovery key signs only if the primary key is lost, and a release it signs stops trusting the primary key:

- **Key ID:** `vok-recovery-20261223`
- **Public key (raw hex):** `76a877232273451c3a0de2266cade3ad8403c4503cddcc849faa28d9090f567f`

`vok upgrade` refuses any catalog whose newest release is older than the installed version.

Verify the live release catalog independently with OpenSSL 3 and `xxd`:

```sh
cat <<'EOF' > vok-release.pub.pem
-----BEGIN PUBLIC KEY-----
MCowBQYDK2VwAyEAdwcKqm0X6A8WCccxZHayrytzJzTflmvwLaKZG4UhzBM=
-----END PUBLIC KEY-----
EOF
curl -fsSL https://vok.sh/api/releases -o releases.json
curl -fsSL https://vok.sh/api/releases.sig | tr -d '[:space:]' | xxd -r -p > releases.sig
openssl pkeyutl -verify -pubin -inkey vok-release.pub.pem -rawin -in releases.json -sigfile releases.sig
```

## Security Architecture and Threat Model

For the full threat model, compiler and runtime guarantees, cryptography and TLS audit status, Trusted Computing Base (TCB), reproducible Stage-0 source bootstrap, and OS isolation contracts, see [Security Architecture](docs/internals/security.md).
