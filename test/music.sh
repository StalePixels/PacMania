#!/bin/bash
# music.sh [SECONDS]: the music player beside the original's, for each tune.
cd "$(dirname "$0")/.." || exit 2
mkdir -p build/test
python3 test/files.py build/test || exit 2
cc -O2 -Wall -Wextra -o build/test/music test/sound/music.c src/tunes/music.c test/z80/z80.c || exit 2
build/test/music build/test/MUSIC.bin "${1:-300}"
