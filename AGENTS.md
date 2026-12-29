# PacMania

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/PacMania.nex`. `make release` builds `build/release/PacMania.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `src/spooge.h` has the pages below, and
"Memory" here has the others.

## How this game works

`docs/map.md` describes the original: where everything is, and the rules of the
game. An address in the code, such as `orig(0x78B2)`, is one of the original.

| Files | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start, the frame interrupt, the state of the game, `orig` |
| `src/game/` | bank 12 | `play.c` the loop, `view.c` the maze, `things.c` the sprites, `panel.c` text and panel, `front.c` menu, scenes and scores, `effects.c` the beeper |
| `src/rules/` | bank 13 | the rules. State only: no picture, sound or wait |
| `src/tunes/` | page 31 | the music player, from the interrupt |

`src/rules/from.h` takes the start places and the ghosts' frames out of the
original's code. No value of the original is in a table here.

`rules_call` takes the game to the rules. The rules report pills, sounds, a new
target and a new score in `events`, and `events_do` acts on them.

`src/rules/rules.c` and `src/tunes/music.c` also compile on a computer. The
tests run them beside the original's code, so they include nothing of the Next.

### Time

A pass of the original is 3.5 frames of 50 Hz. `round_play` counts it in 42
parts: a frame is 12 of them at 50 Hz and 10 at 60 Hz. A pass changes the state
at once. The pictures until the next pass move everything from its last place to
the new one (`between`).

A beeper effect stops the game, as in the original. It sets `stopped`, and the
loop then counts frames from there. The effects run at 3.5 MHz with the
original's loop times. The interrupt always runs at 28 MHz.

### Picture

- `world_draw` draws the whole maze, 512x512 pixels, to RAM at the start of a
  round. A pill that is eaten is drawn over there.
- `view_draw` copies 160x176 of it to the hidden Layer 2 by DMA, and `view_show`
  flips. The panel is on both Layer 2, so everything that draws on it draws
  twice.
- All 102 patterns are in sprite pattern RAM at 4 bits. A ghost's colour is its
  palette group.
- Layer 2 palette: 0 to 127 are common, in ramps of 8 by the Spectrum's colours.
  128 to 191 are the maze. `maze_colours` makes them from the tables in
  `ramps.h`, by the maze and the colour of the round.

### Memory

| Pages | What |
|---|---|
| 11 | in MMU slot 3 all the time: the map of characters at 0x6000, the ghosts' hints at 0x7000 |
| 18 to 23, 32 to 37 | the two Layer 2 |
| 24, 25 | bank `game` |
| 26, 27 | bank `rules` |
| 31 | page `tunes` |
| 48 to 52 | the original's program, 0x6000 to 0xFFFF |
| 53 | the original's music |
| 54 to 59 | pictures: things, font, characters |
| 64 to 95 | the world. During the start, the panel |

The code in bank `game` reads through MMU slots 0 and 1 and writes through slot
2, and puts them back. A file call needs all three as the NEX found them.

### Pictures

`tools/art/tables.py` writes `gfx/pictures.json` from the map, and
`tools/art/paint.py` paints every picture from the original's shapes, with the
palettes and `ramps.h`. Then run `tools/masks.py make`. Change the rules in
`paint.py`, not a PNG.

### Rules for a change

- A change to `src/rules/` keeps `test/rules` the same as the original.
- A fault of the original stays, with a comment that it is one.
- A text comes from the player's file, by its address.
