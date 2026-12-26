#!/bin/sh
# SPDX-FileCopyrightText: 2026 Giz Inc.
# SPDX-License-Identifier: Apache-2.0
# platform.sh WORK: what a checkout must do on a system of its own: the CI job of each platform runs it, and so may any machine.
# WORK is a folder for the programs that it builds.
set -eu
work=$1
bin/vok bootstrap; echo "platform: bootstrap ok"
test "$(bin/vok tests/language/examples/norm.vok)" = 15; echo "platform: a program runs ok"
bin/vok test examples/start/main.test.vok; echo "platform: a test runs ok"
# A release program finds its TLS entries by name on a Mac: only a linked one shows that they are there.
bin/vok build --release tests/sdk/tls/tls.vok -o "$work/tls"; echo "platform: a release build ok"
(cd tests/sdk/tls && "$work/tls") | cmp - tests/sdk/tls/tls.expected; echo "platform: TLS ok"
if [ "$(uname -s)" = Linux ]; then
  test "$(bin/vok run tests/vm/platform/bridge.py)" = "bridge ok"; echo "platform: CPython's C modules ok"
  test "$(bin/vok run tests/vm/platform/errors.js)" = "errors ok"; echo "platform: JavaScript errors ok"
fi
echo "platform: all steps ok on $(uname -s) $(uname -m)"
