#!/bin/sh
# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0
# .github/apt.sh PACKAGE...: installs the build tools on a CI machine. It takes 20 s; one machine of 16 hung in it for
# 18 minutes and held the whole run (2026-12-24), so a try that takes over two minutes ends and starts again.
rm -f /etc/apt/sources.list.d/microsoft*.list
for try in 1 2 3; do
    timeout -k 10 120 sh -c 'apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 update && apt-get install -y --no-install-recommends "$@"' sh "$@" </dev/null && exit 0
    echo "apt.sh: try $try failed or took over 120 s" >&2
    timeout -k 10 60 dpkg --configure -a </dev/null || true
done
exit 1
