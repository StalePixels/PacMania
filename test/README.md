# Tests

Build what a test needs first. The original is `original/Pac-Mania.dsk`.

| Test | Needs | What it compares |
|---|---|---|
| `test/rules.sh [PASSES SEEDS]` | a C compiler | the rules with the original's code, after each pass: places, frames, score, map and hints. The original runs in the Z80 of `test/z80/` |
| `test/music.sh [SECONDS]` | a C compiler | the sound chip's registers after each interrupt, for all tunes |
| `test/run.sh start` | the emulator | the start-up: it ends, and Layer 2 has the loading screen |
| `test/run.sh download` | the emulator, and the network | the program gets the original from the server, and the file is the same |
| `test/run.sh play` | the emulator | nothing by itself. It prints the state of the game, with the keys and pictures that you ask for |
| `tools/map/check.py` | | the map with the original |

The emulator tests use MAME with a harness that starts NextZXOS from an SD card image. These variables name what they need:

| Variable | |
|---|---|
| `PINESY_HARNESS` | the folder of the harness, with `run.py` |
| `TYPE` | `debug` or `release`, the build to run. `debug` if it is empty |

`play` also reads `PACMANIA_SECONDS`, `PACMANIA_KEYS`, `PACMANIA_POKES` and `PACMANIA_SHOTS`. `test/play.lua` has their form.
