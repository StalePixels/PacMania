#!/bin/bash
# rules.sh [PASSES SEEDS]: the rules beside the original, in 4 processes.
cd "$(dirname "$0")/.." || exit 2
mkdir -p build/test
python3 test/files.py build/test || exit 2
cc -O2 -Wall -Wextra -o build/test/compare test/rules/compare.c src/rules/rules.c test/z80/z80.c || exit 2
n=$(( (${2:-40} + 3) / 4 )) parts= bad=0
for i in 0 1 2 3; do
    build/test/compare build/test/SCREEN.bin build/test/PROGRAM.bin "${1:-3000}" $((i * n)) $n > build/test/rules$i.log 2>&1 &
    parts="$parts $!"
done
for p in $parts; do wait "$p" || bad=1; done
tail -n 8 build/test/rules?.log
exit $bad
