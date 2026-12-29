# The map of the original

Where everything is in `Pac-Mania.dsk`, how it is stored, and how the game behaves. Addresses are those of the running original, in hexadecimal. `tools/map/map.json` has the place of each item in the disk file. `tools/map/build.py` writes it, and `tools/map/check.py` decodes every item and lists the bytes that are in none.

## The disk

40 tracks of 9 sectors of 512 bytes. A +3DOS directory is at the start of track 1. Each file has a header of 128 bytes, and its data is plain.

| File | Bytes | In memory |
|---|---|---|
| `SCREEN` | 6912 | the loading screen, 4000 |
| `PROGRAM` | 40960 | 6000 to FFFF. It starts at 7530 |
| `MUSIC` | 4500 | C000, in bank 1 of a 128K |
| `DISK`, `PLUS3` | | the BASIC loader, and the routine that moves the music |

What is in no item: the headers of the tracks, the ends of the last sectors, and the tracks with no file.

## Pictures

| What | Where | Form |
|---|---|---|
| Things | BB38 | 86 pictures of 16x16, 32 bytes each. The frame is the number |
| Masks | C5F8 | 46 of 16x16. A set bit is a pixel of the thing. B418 has the mask of each frame |
| Points | CBB8 | 16 of 16x8, then their 16 masks. 0 to 4 are for ghosts, 6 to 15 for items. The game copies one into frame 51 (ghost) or 55 (item) |
| Characters of the mazes | F800 | 139 of 8x8. At the start, the game copies 6B to 8A |
| Pills | B3F8 | 3 of 8x8: the pill of maze 4, the pill of the others, and a full one. The one of the maze goes to character 9 |
| Panel | D000 | a whole screen with its colours: the frame of the view, the logo and the boxes. The maze goes over it later |
| Font | 844A | 8x8, from the space (20) on |
| A life | in the panel, at (176, 80) | 16x16, five times |
| First round | 8354 | 22 rows of 6 characters: a block of each maze |

| Frames | What |
|---|---|
| 00 to 04, 05 to 09, 0A to 0E, 0F to 13 | Pac-Man down, up, left, right. The mouth opens from the first to the last |
| 14, 17, 1A, 1D | a ghost down, up, left, right: 3 each |
| 20, 23, 26, 52 | a blue ghost down, right, left, up: 3 each |
| 29 to 2C | Pac-Man goes away |
| 2D, 30, 33 | a ghost that looks at Pac-Man down, left, right: 3 each |
| 36, 39, 3C | a ghost that jumps down, left, right: 3 each |
| 3F to 42 | eyes down, up, left, right |
| 42 to 48 | the items for points |
| 49, 4A, 4B | the item for speed, the item for blue ghosts, a power pill |
| 4C to 4F | a ghost comes back |
| 50, FF | nothing, an eaten power pill |

## The screen

The view is 160x176 pixels, at (8, 8). The panel is at its right. The view shows a world of 512x512 pixels that joins with itself at the left and right.

The world is a map of 64 columns and 64 rows of characters, at D000. The routine at 6000 builds it:

1. A maze has a list of blocks of 8 characters and a map of blocks, 8 to a row.
2. Row `n` moves to the right by `(255 - n) / 2` characters, and turns around at the end. This makes the slope.
3. The floor character of the maze (37 in maze 1, 0A in the others) becomes FF.
4. The first character 6B becomes 8A.

| Maze | Blocks | Map | Length |
|---|---|---|---|
| 1 Block Town | 612F | 642F | 336 |
| 2 Pac-Man's Park | 657F | 6A9F | 344 |
| 3 Sandbox Land | 6BF7 | 6F7F | 328 |
| 4 Jungly Steps | 70C7 | 7327 | 384 |

The characters FF (floor), 7D and 09 (a pill) are open to everyone. FD is open to ghosts, and 6A and 6B to ghosts that go up or down. 70 stops a ghost that goes right. FD is empty.

All of the view has the colour of the round. Only the cells at Pac-Man are yellow, 2 across and 2 to 6 up, by his height.

## Texts

The routine at 807F prints. A text ends with 0. 0D starts a new line under the start of the text. A line with 0C before it is for a 128K only. The third 02 of the title text is at the control that is selected, and characters after it are inverse.

## Time

Nothing paces the main loop. A pass takes 3.2 to 4.3 frames of a 48K, 3.5 in the middle: more things take longer. When Pac-Man stands still, a delay fills the time. So the engine gives every pass 3.5 frames.

An effect of the beeper stops the game while it sounds.

## Controls

| | Keyboard | Kempston | Sinclair |
|---|---|---|---|
| Left, right | Z, X | the stick | 6, 7 |
| Up, down | O, K | the stick | 9, 8 |
| Jump | SPACE | fire | 0 |

M turns the music on and off. CAPS SHIFT with P stops the game until P. CAPS SHIFT with Q ends it. Left with right, or up with down, is no key at all, and then a jump does not start either.

## How the game behaves

`src/rules/` has these rules. `test/rules/` runs them beside the original.

### Pac-Man

He is always at (5F, 48) in the view, and the view moves. A pass has one move, or two while he is fast. A move is 4 pixels left or right, or 1 pixel across and 2 up or down.

- A new direction counts only at a place for a turn: x is a multiple of 8, or, when he goes up or down, y is. It counts when that way is open. Else he goes on as before.
- Left and right look at three characters in a row, and one that is open is enough. Up and down look at two.
- A jump has 24 steps, one for each move, with the heights at 8CCB, 24 pixels at most. He can turn during a jump and cannot eat pills.

### Pills and items

A pill is 60 points. A pill goes when Pac-Man looks at it from the one place where x and y fit, on the floor. After each quarter of the pills and one more, an item comes: three in a round. 83D8 has them for each round: the frame, with bit 7 for a special one, and the colour. An item stays for 200 passes that have an odd number.

| Item | Points | What it does |
|---|---|---|
| 43 to 48 | 3000 to 8000 | |
| 49 | 1000 | 200 passes with two moves |
| 4A | 2000 | all ghosts are blue for longer (52 passes), and count double from then on |
| 4B, a power pill | 300 | all ghosts are blue for the time of the round |

Points of ghosts: 200, 400, 800, 1600, 3200, then 7650. When they count double, every second one is left out. The count starts again with a power pill, but not while a ghost is still blue.

At 100000 points there is one more life. The test is on the low 16 bits, so a score that goes past 131071 before the test does not get it. That is a fault of the original.

### Hits

A thing hits Pac-Man when it is less than 14 pixels away across, less than 6 up or down, and less than 8 in height. The places are those of the last picture. A ghost that is over or under him looks at him for 10 passes.

### Ghosts

There are always six. 7FDF has 8 bytes for each round: the time that ghosts are blue, the colour, the maze, whether ghosts follow him, a byte that nothing uses, how many of them jump, and two that nothing uses.

A ghost moves 2 pixels left or right at places 0 and 4 of 8, and 4 at the others, or 1 across and 2 up or down. A blue one always moves 2, and stands still in every fourth pass when it goes up or down.

A second map of 64x64 bytes helps them:

| Bits | What |
|---|---|
| 0, 1 | the way that Pac-Man took from here |
| 2 to 4 | how new that is, 7 when he was just there |
| 5 | bits 6 and 7 are set |
| 6, 7 | the way back to the start. The first ghost here sets it |

At a corner (y in the first 2 pixels of a character, x in the last 2) a ghost does this:

1. In a round where ghosts follow, while he does not jump, it takes his way when that is newer than 0.
2. It looks to one side, the other side than the last time. When that is open and his way is newer than 1, it takes his way. In a round where they do not follow, the way gets older by 1 each time, and when it is older than 3 the ghost takes it only half of the time.
3. Else it turns to that side half of the time.
4. At a wall it takes his way when there is one, or turns.

A blue ghost takes the opposite of his way. Eyes take the way back, and at the start they become a ghost again.

Random bits come from the R register and from the bytes of the program at 7530 to 7937.

At the start of a round the ghosts wait for 1 to 16 passes, and 20 passes have already run. From round 4 on, the ghosts that jump are as high as he is, less 7.

A list at B1A7 for each maze should give a fixed way for some cells. The routine takes the wrong bits, and only clears those cells. That is a fault of the original too.

### Rounds

| Choice at the start | Round | Points when it is finished |
|---|---|---|
| Block Town | 1 | |
| Pac-Man's Park | 2 | 70000 |
| Sandbox Land | 4 | 150000 |

The table at 78B2 has a fourth choice that nothing can select. ENTER on the first choice starts with round 6, when RANDOMIZE 201 ran in BASIC before the game. Before rounds 1, 2, 4 and 6 there is a scene. After round 19 the game shows a text and the scores, and starts again with round 1.

A game has 4 lives in store. With credits left, a player can go on with the last round. There are 3 credits.

## Sound

### Effects

Each one writes to port FE in loops.

| Number | When | Length |
|---|---|---|
| 0 | a ghost caught him | 51 ms |
| 1 | an item is eaten | |
| 2 | after a round | |
| 3 | sets effect 4 to its start | |
| 4 | each picture while he goes away, with the next pitch at BABC | to 89 ms |
| 5 | he is gone | 275 ms |

A pill clicks for 2 ms. Blue ghosts click in each pass.

### Music

On a 128K, the interrupt at B46E calls C000 with the tune in A and the loudest volume in C. The volume goes down after a start and before an end. Tune 0 is for mazes 1 and 3, tune 2 for maze 2, and tune 3 for maze 4. A tune that ends starts again, but tune 1 does not.

| Where | What |
|---|---|
| CBEB | 6 bytes for each tune: the lists of its 3 channels |
| CB83, CBB7 | low and high bytes of the patterns |
| CD72 | voices of 10 bytes |
| C049 | the periods of the notes |
| CE32 | arpeggios, 8 bytes each |

A list has a pattern number below 80. Before it can come 80 and more for a number of repeats, C0 and more with a byte for the voice in one of 8 places, and FE with a byte for the key. FF ends the list.

A pattern has a note with its length. 7F is a rest, and 7E has a period of its own after it. 80 to 87 select one of the 8 voices, 88 to BF an arpeggio, and FF ends the pattern.
