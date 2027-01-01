---
description: Install the native Vok CLI, then run, test and build your first program.
---
# Quickstart

Install the toolchain and create a project. Then run, test, change and build it on your computer.

## 1. Install

On Linux and macOS, run the native installer. On macOS, install Apple's Command Line Tools first with `xcode-select --install`.

```sh
curl -fsSL https://vok.sh/install | sh
export PATH="$HOME/.vok/bin:$PATH"
vok --version
```

On Windows x64, use PowerShell.

```powershell
irm https://vok.sh/install.ps1 | iex
```

**Direct binary install (no `curl | sh`).** In air-gapped, enterprise, or sandboxed environments where piping a remote
shell script is disallowed, fetch the release catalog (`https://vok.sh/api/releases`) and its hex-encoded detached Ed25519
signature (`https://vok.sh/api/releases.sig`), verify the signature against the pinned public key
(`77070aaa6d17e80f1609c7316476b2af2b732734df966bf02da2991b8521cc13`, also listed in
[SECURITY.md](https://github.com/vok-sh/vok/blob/main/SECURITY.md#release-signing-keys)), and then verify your target
installer's SHA-256 against the verified catalog (or GitHub release `SHA256SUMS`):

```sh
cat <<'EOF' > vok-release.pub.pem
-----BEGIN PUBLIC KEY-----
MCowBQYDK2VwAyEAdwcKqm0X6A8WCccxZHayrytzJzTflmvwLaKZG4UhzBM=
-----END PUBLIC KEY-----
EOF
curl -fsSL https://vok.sh/api/releases -o releases.json
# Decode the hex signature (`xxd` is in the `xxd` package on Debian/Ubuntu) and verify:
curl -fsSL https://vok.sh/api/releases.sig | tr -d '[:space:]' | xxd -r -p > releases.sig
openssl pkeyutl -verify -pubin -inkey vok-release.pub.pem -rawin -in releases.json -sigfile releases.sig

# Then extract the installer URL and its content-addressed SHA-256 from the Ed25519-signed releases.json:
# (replace TARGET with e.g. x86_64-unknown-linux-gnu, aarch64-apple-darwin, or x86_64-pc-windows-gnu)
TARGET="x86_64-unknown-linux-gnu"
URL=$(jq -r --arg t "$TARGET" '.[] | select(.target == $t) | .installer' releases.json)
SHA="${URL##*/}"
curl -fsSL "$URL" -o vok-installer
echo "$SHA  vok-installer" | sha256sum -c -
```

**Non-interactive CI / agent setup.** Core toolchain components (`compiler`, `native`, and `wasm` for `--wasm`) download on first build; optional components (`llm`, `db`, `vm`, `embedded`, etc.) prompt for `[y/N]` approval unless you pass `--yes` (`-y`) or set `VOK_YES=1`. Without an interactive terminal (CI, scripts, SSH, or background `vok serve`), set `VOK_YES=1` so component downloads do not stop at the prompt. Set `VOK_OFFLINE=1` to refuse all network access (including daily update checks) after setup:

```sh
VOK_YES=1 vok component add --yes compiler native
# Optional embedded VokDB or headless LLM serving:
VOK_YES=1 vok component add --yes embedded
VOK_YES=1 vok serve qwen3.5-0.8b
```

**Plan for the first build.** On Linux x64, the core toolchain (`core`, `compiler`, and `native`) unpacks to ~490 MiB. The first `vok test` or
`vok live` downloads them on demand unless pre-installed above. Pure-SDK programs build to a single static binary;
hosted apps linking `@vok/*` domain libraries place only the reachable runtime `.so` libraries alongside the executable
(defaulting to `dist/` when `-o` is omitted). Run `vok component list` to inspect installed components. See
[Packages and components](guides/packages.md).

### Platforms

Releases are published for Linux x86-64 and ARM64 (`aarch64`), macOS (Apple Silicon and Intel, 11 or later), and Windows x64. On Linux, pure-SDK programs build as `static-pie` executables with the Vok C library built in and run on glibc or musl distributions; web (`@vok/app`), database (`@vok/sdk-sql`), and GPU programs load shared libraries (glibc 2.27+ / GPU drivers, so on musl systems AI models run on CPU).
macOS uses Apple's Command Line Tools to compile and link programs. The
[release catalog](https://vok.sh/api/releases) lists every published release with its target and version.

## 2. Make a project

```sh
vok init hello
cd hello
```

| File | Contents |
| --- | --- |
| `main.vok` | The program |
| `main.test.vok` | Its test |
| `vok.json` | The package manifest, entry file, permissions, and dependencies |

Keep the files that match your template. You need only one manifest.

| Template | Entry | Test | Manifest | Run in the project folder |
| --- | --- | --- | --- | --- |
| Default CLI (`vok init hello`) | `main.vok` | `main.test.vok` | `vok.json` | `vok run main.vok` |
| Todo web app — Native Vok (`vok init my-app --template todo`) | `main.vok` | `model.test.vok` | `vok.json` | `vok live main.vok` |
| Todo web app — TypeScript (`vok init my-app --template todo-ts`) | `app.ts` | `model.test.ts` | `package.json` for TypeScript tooling | `vok live app.ts` |

The two web apps keep their data in SQLite and load the library of your system. macOS and Windows have it. On a new Linux system or in a
container, install it first: `sudo apt install libsqlite3-0` (Debian, Ubuntu) or `sudo dnf install sqlite-libs` (Fedora). Without it the app
stops and says what to install.

## 3. Run it

`main.vok` is:

```vok
export function greeting(): string {
    return "Hello, Vok!";
}

function main(): void {
    console.log(greeting());
}
```

```sh
vok run main.vok
```

```text output
Hello, Vok!
```

The first run compiles the program to native code against the prebuilt standard library. Later runs start from the
cache. `vok main.vok` is the short form.

To add a file, write it and import it by its path: `import {name} from "./name.vok";`. No other step is necessary.

## 4. Test it

```sh
vok test
```

`vok test` runs each `test("name", () => { ... })` of the `.test.vok` and `.test.ts` files under the folder. It keeps a pass until the code that
the test covers changes. A test file with no such test fails.

## 5. Change it live

```sh
vok live main.vok
```

`vok live` runs the program and replaces its code each time you save a file. Named state stays, and a function that
is running finishes on the code that it started with. When you change a type of which a running server holds a value, the
terminal tells you to restart the program.

## 6. Check, format and build it

```sh
vok check main.vok       # type-checks and runs affected tests (add --types to skip tests)
vok fmt main.vok         # lay out the file
vok build --release main.vok -o hello
./hello
file hello && ls -lh hello; ldd hello  # Linux: static-pie ELF ("statically linked" or "not a dynamic executable")
```

The result is a native executable that holds the runtime: copy it to a machine without the toolchain and it runs.

## 7. Serve a local model and connect a coding agent

Install the AI profile (`curl -fsSL https://vok.sh/install | sh -s -- --profile ai`), start a starter model (add `--cpu` on CPU-only machines), and connect an agent in a second terminal once the server is ready:

```sh
vok serve qwen3.5-0.8b --cpu
# In a second terminal after the server prints its listening address:
vok llm connect claude --url http://127.0.0.1:8000 --write --verify
```

## Keep the toolchain current

| Task | How |
| --- | --- |
| Upgrade | `vok upgrade` |
| Select a toolchain version | Set `VOK_VERSION=VERSION` for one command, or run `vok upgrade --version VERSION`. |
| Use an editor | `vok vscode` installs the Vok extension into VS Code; it finds VS Code where it was installed, or says how to install it. Other editors start `vok lsp` and `vok debug --dap` ([editors](guides/editors.md), [debugging](guides/debugging.md)). |
| Uninstall | `vok uninstall` (pass `--yes` in scripts). Downloaded models (`~/.local/share/vok`) and cache (`~/.cache/vok`) stay until you remove them by hand. |

A version never changes after it is published. Each file of a release has a SHA-256 in an envelope signed with
Ed25519, and the third-party notices are in `share/licenses/`. Vok is open source under the Apache 2.0
[license](https://github.com/vok-sh/vok/blob/main/LICENSE).

## Choose your next step

After the first program, choose the shortest path to a useful result.

| Goal | Next page | Result |
| --- | --- | --- |
| See the platform quickly | [Learning and examples](learning.md#examples) | Run one recipe for each concept |
| Learn the language | [Language guide](guides/language.md) | Write typed native programs |
| Come from TypeScript | [Differences from TypeScript](reference/typescript.md) | Know every difference on one page |
| Build a web application | [VokApp guide](guides/app.md) and [Todo lab](labs/todo-app.md) | Ship routes, forms, data and tests |
| Use GPUs and devices | [Hardware guide](guides/hardware.md) | Kernels, tensors and devices from Vok |
| Run language models | [Vok Inference](https://vok.sh/inference) | Serve and chat with models on your GPU |
| Serve an app | [Serve HTTPS](guides/app-deploy.md#serve-https) | Use your own domain and certificate |

