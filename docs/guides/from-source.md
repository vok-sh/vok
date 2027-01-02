---
description: Build Vok from the newest source and use it for programs and local models, next to or instead of the installed release.
---
# Run the newest Vok from source

Use this page to try a change before its release, or to test a fix. For daily work, [install the release](../quickstart.md#1-install).

An installed Vok can stay. The source build has its own folder and its own compiler, and it does not change the installed one.

`main` is the development branch. Its tests run on every change, but it can still hold faults that a release does not have.

## 1. Build

On Ubuntu 24.04 or Debian 13 and later:

```sh
sudo apt install clang lld cmake xz-utils zstd curl git libssl-dev libsqlite3-dev
cd ~
git clone --depth 1 https://github.com/vok-sh/vok
cd vok
bin/vok bootstrap
bin/vok --version
```

The last line prints `vok source` and the identity of the compiler. Type `bin/vok`, not `vok`: a plain `vok` is the
installed release. If you already have a checkout in `~/vok`, [update it](#4-update-go-back-remove) instead.

Other systems and compiler versions are in
[Build and test](https://github.com/vok-sh/vok/blob/main/CONTRIBUTING.md#build-and-test).

On 2 January 2027 a clean build took between 3 and 4 minutes on a free 32-thread desktop and on a 128-thread server, and 6 minutes on a busy desktop.
The first use of a command, such as `serve`, compiles its libraries once. Later starts reuse them.

## 2. Use it

Write `bin/vok` where a guide says `vok`. It works from any folder:

```sh
~/vok/bin/vok run hello.vok
```

To call it by a short name, link it. The installed `vok` stays as it is:

```sh
mkdir -p ~/.local/bin
ln -s ~/vok/bin/vok ~/.local/bin/vok-main
vok-main --version
```

Both keep models in `~/.local/share/vok/models`, so a model is not downloaded again.

## 3. Serve a model

This is the command for 16 users on one RTX 5090. Choose the command for your card in
[Many users on one GPU](many-users.md) or [Local AI on 32 GB of VRAM](local-ai-32gb.md).

```sh
bin/vok serve vok-sh/Qwen4-35B-A3B-Vok-NV4 --slots 16 --context 32768 --kv 8
```

Wait for the line that says `ready at`. On a new machine with an RTX 5090, the first start took about 5 minutes: it
built the server and downloaded 34 GB at about 500 MB/s. Then ask it something:

```sh
curl http://127.0.0.1:8000/v1/chat/completions -H 'content-type: application/json' \
  -d '{"model":"vok-sh/Qwen4-35B-A3B-Vok-NV4","messages":[{"role":"user","content":"Name three primes."}]}'
```

When you publish a measurement, name the commit: `git rev-parse --short HEAD`.

## 4. Update, go back, remove

```sh
cd ~/vok
git switch main
git pull
bin/vok bootstrap
bin/vok --version
```

This builds only what changed. Vok finds changes by the content of the files, so you do not have to delete anything first.
To build everything from zero, use an empty cache: `rm -rf build && VOK_CACHE="$(mktemp -d)" bin/vok bootstrap`.

To use one exact commit:

```sh
git fetch --depth 1 origin COMMIT
git checkout COMMIT
```

`git switch main` brings you back to the newest source.

To remove it, delete the folder and the link. The build cache is `~/.cache/vok`. An installed release does not need it.

## When it fails

| You see | Do this |
| --- | --- |
| `waiting for a build slot` | Another build runs, or memory is short. It continues by itself. |
| a missing `clang`, `ld.lld` or header | Install the packages of step 1. On Debian 12, use LLVM 18 and `VOK_CLANG=clang-18`. |
| `bootstrap seed checksum mismatch` | The checkout is damaged. Clone it again. |

For anything else, [open an issue](https://github.com/vok-sh/vok/issues) with the command, its output and the commit.
