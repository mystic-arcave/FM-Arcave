#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The Mystic Arcave profile's format (firmware/src/mystic_profile.h) on a place in RAM that behaves as flash: tests/profile_test.c
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
"${CC:-cc}" -O1 -Wall -Wno-unused-function -Ifirmware/src -o build/host/profile_format tests/profile_test.c
build/host/profile_format
