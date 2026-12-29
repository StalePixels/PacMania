# Pac-Mania Enhancer

A mod of the Spectrum game Pac-Mania for the ZX Spectrum Next, with 256-colour pictures, hardware sprites and a new picture on every video frame. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

Pac-Man is back in four mazes that are too large for the screen. Eat every pill, and jump over the ghosts that you cannot avoid. From round 4 on, some of them jump too. The rules, the mazes, the texts, the tunes and the speed are those of the original of 1988.

In the original, a ghost has the colour of the round. Here each of the six has a colour of its own.

<img src="docs/screenshots/block-town.png" width="256" height="192" alt="Three ghosts run after Pac-Man in Block Town"> <img src="docs/screenshots/sandbox-land.png" width="256" height="192" alt="Pac-Man and two ghosts between the pyramids of Sandbox Land"> <img src="docs/screenshots/jungly-steps.png" width="256" height="192" alt="Pac-Man on the steps of the last maze, with two ghosts below him">

## Get the game

The game is on SPUN, the Next's package manager: [Pac-Mania Enhancer](https://spun.nextbestnetwork.com/catalogue/ta1h0m). On a Next with SPUN:

```
.spun get ta1h0m
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/ta1h0m/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/pac_mania](https://www.stalepixels.com/dev/spooge/pac_mania/).

## Start it

Put `PacMania.nex` in a folder on the SD card and open it in the NextZXOS Browser. The first run downloads `Pac-Mania.dsk`, the original disk, through the Next's WiFi and saves it beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Controls

Choose with 2 to 4 in the menu. 1 or jump starts the game, and H shows the high scores.

| | Left | Right | Up | Down | Jump |
|---|---|---|---|---|---|
| 2 Keyboard | Z | X | O | K | SPACE |
| 3 Kempston | left | right | up | down | fire |
| 4 Sinclair | 6 | 7 | 9 | 8 | 0 |

| Key | |
|---|---|
| M | music on or off |
| CAPS SHIFT and P | pause. P goes on |
| CAPS SHIFT and Q | the end of the game |

Then choose the first round. Two of the later ones have a bonus when you finish them.

## What to eat

| | Points | |
|---|---|---|
| A pill | 60 | |
| A power pill, P | 300 | the ghosts turn blue, and you can eat them |
| A blue ghost | 200 to 7650 | more for each one after the last power pill |
| Fruit and sweets | 3000 to 8000 | three times in each round. The box in the panel shows which |
| G | 1000 | you are fast for some time |
| R | 2000 | the ghosts are blue for longer |

There is one more life at 100000 points. A game takes one of 3 credits. With credits left, you can play the last round again.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/PacMania.nex` and `make release` builds `build/release/PacMania.nex`. The release takes minutes, because the compiler looks for better code. The build does not need the original file.

[docs/map.md](docs/map.md) describes the original. [AGENTS.md](AGENTS.md) describes the program, and [test/README.md](test/README.md) the tests.

## The original

Pac-Mania is a game by Namco. Grandslam published the Spectrum version in 1988. It belongs to its owners, and nothing of it is in this repository or in the NEX.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
