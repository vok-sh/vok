#!/bin/sh
# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0
# .github/apt.sh PACKAGE...: installs only missing build tools on a CI machine so preinstalled packages are never
# gratuitously upgraded across 20+ runners. GitHub's own Ubuntu mirror sometimes gives a machine almost nothing: one of
# 16 stood 18 minutes in it and held the whole run (2026-12-24). So the download is bounded, a later try takes Ubuntu's
# main server and keeps what the earlier ones got, and only then is anything installed: a stopped download leaves no
# half-installed package and no lock.
usr_bin=${APT_USR_BIN:-/usr/bin}
link_dir=${APT_LINK_DIR:-/usr/local/bin}

clang_major_ok() {
    ver=$(clang --version 2>/dev/null | sed -n 's/.*version \([0-9][0-9]*\).*/\1/p' | head -n 1)
    [ -n "$ver" ] && [ "$ver" -ge 18 ] 2>/dev/null
}

link_versioned() {
    for v in 23 22 21 20 19 18; do
        case "$1" in
            clang)
                [ -x "$usr_bin/clang-$v" ] && [ -x "$usr_bin/clang++-$v" ] || continue
                mkdir -p "$link_dir" || return 1
                ln -sf "$usr_bin/clang-$v" "$link_dir/clang" && ln -sf "$usr_bin/clang++-$v" "$link_dir/clang++" || return 1
                [ ! -x "$usr_bin/asan_symbolize-$v" ] || ln -sf "$usr_bin/asan_symbolize-$v" "$link_dir/asan_symbolize"
                return 0 ;;
            lld)
                [ -x "$usr_bin/ld.lld-$v" ] && [ -x "$usr_bin/lld-$v" ] && [ -x "$usr_bin/wasm-ld-$v" ] || continue
                mkdir -p "$link_dir" || return 1
                ln -sf "$usr_bin/ld.lld-$v" "$link_dir/ld.lld" && ln -sf "$usr_bin/lld-$v" "$link_dir/lld" && ln -sf "$usr_bin/wasm-ld-$v" "$link_dir/wasm-ld" || return 1
                [ ! -x "$usr_bin/lld-link-$v" ] || ln -sf "$usr_bin/lld-link-$v" "$link_dir/lld-link"
                return 0 ;;
        esac
    done
    return 1
}

preinstalled() {
    case "$1" in
        cmake) command -v cmake >/dev/null 2>&1 ;;
        clang) { command -v clang >/dev/null 2>&1 && command -v clang++ >/dev/null 2>&1 && clang_major_ok; } || link_versioned clang ;;
        lld) { command -v ld.lld >/dev/null 2>&1 && command -v lld >/dev/null 2>&1 && command -v wasm-ld >/dev/null 2>&1; } || link_versioned lld ;;
        *) return 1 ;;
    esac
}

missing=""
for pkg in "$@"; do
    status=$(dpkg-query -W -f='${Status}\n' "$pkg" 2>/dev/null || true)
    if [ "$status" != "install ok installed" ] && ! preinstalled "$pkg"; then
        missing="$missing $pkg"
    fi
done
set -- $missing
[ $# -gt 0 ] || exit 0
[ ! -w /etc/apt/sources.list.d ] || rm -f /etc/apt/sources.list.d/microsoft*.list
for try in 1 2 3 4; do
    timeout -k 5 $((60 * try)) sh -c 'apt-get -o Acquire::Languages=none -o Acquire::Retries=2 -o Acquire::http::Timeout=15 update &&
        apt-get -o Acquire::Retries=2 -o Acquire::http::Timeout=15 install -y --download-only --no-install-recommends "$@"' sh "$@" </dev/null &&
        exec apt-get install -y --no-install-recommends "$@" </dev/null
    echo "apt.sh: try $try did not get the packages in $((60 * try)) s" >&2
    pkill -9 -x apt-get; sleep 1
    [ ! -f /etc/apt/apt-mirrors.txt ] || echo "http://archive.ubuntu.com/ubuntu/" > /etc/apt/apt-mirrors.txt
done
exit 1
