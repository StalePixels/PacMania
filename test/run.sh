#!/bin/bash
# run.sh start|download|play: a test in the emulator, with no sound. See README.md.
cd "$(dirname "$0")/.." || exit 2
[ -n "$PINESY_HARNESS" ] || { echo "run.sh: set PINESY_HARNESS to the folder of the harness"; exit 2; }
type=${TYPE:-debug}
export PINESY_HARNESS_RUNS=$PWD/build/runs PINESY_HARNESS_PROBE=$PWD/test/$1.lua
[ "$1" != download ] || PINESY_HARNESS_PROBE=$PWD/test/start.lua
export PACMANIA_NEX=$PWD/build/$type/PacMania.nex PACMANIA_MAP=$PWD/build/$type/tmp/PacMania.map PACMANIA_ORIGINAL=$PWD/original/Pac-Mania.dsk
"$PINESY_HARNESS/run.py" "$PWD/test/$1.scn" > build/runs/$1.log 2>&1; bad=$?
grep 'harness: ' "build/runs/$1/latest/mame.log" | grep -v 'reset t='
[ "$1" != start ] || test/start.py build/runs/start/latest || bad=1
exit $bad
