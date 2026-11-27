#!/bin/sh
# TEMP_JUMPVOL (this build only): render a jump at KNOB 2 50% and 200%, each with and without the key, and compare
# the jump alone. Its own script so the suite's runner does not take it for one game test (its wide copy, AS name).
for v in 50 200; do
    AS= tests/run_arcave.sh jumpnotes$v > build/host/jumpnotes$v.log 2>&1 &&
        AS= tests/run_arcave.sh jumpnotes${v}q > build/host/jumpnotes${v}q.log 2>&1 || exit 1
done
python3 tests/jumpnotes_level.py build/host/jumpnotes50 build/host/jumpnotes200 > build/host/jumpnotes.log 2>&1
