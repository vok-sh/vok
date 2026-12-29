#!/bin/sh
# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0
# .github/apt.sh PACKAGE...: installs only missing build tools on a CI machine so preinstalled packages are never
# gratuitously upgraded across 20+ runners. GitHub's own Ubuntu mirror sometimes gives a machine almost nothing: one of
# 16 stood 18 minutes in it and held the whole run (2026-12-24). So the download is bounded, a later try takes Ubuntu's
# main server and keeps what the earlier ones got, and only then is anything installed: a stopped download leaves no
# half-installed package and no lock.
missing=""
for pkg in "$@"; do
    status=$(dpkg-query -W -f='${Status}\n' "$pkg" 2>/dev/null || true)
    if [ "$status" != "install ok installed" ]; then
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
