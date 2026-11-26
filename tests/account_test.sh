#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The rock account against a local server (tests/account_test.mjs): Node's own SQLite, which Node 22 keeps behind a flag
set -e
cd "$(dirname "$0")/.."
node --experimental-sqlite --no-warnings tests/account_test.mjs
