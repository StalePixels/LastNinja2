# LastNinja2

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
- `make` builds `build/debug/LastNinja2.nex`. `make release` builds `build/release/LastNinja2.nex`,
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

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

It is a new engine that plays the levels of the original from the player's tape file.
`docs/map.md` says what is in that file and how the original plays. Read it first.

| Path | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start, the time, the way through title, levels, lives and ending |
| `src/rules/` | bank 16. `act.c`, `place.c` and `state.c` in main memory | the rules that all levels share |
| `src/beasts/creature.c` | bank 18 | creatures, traps and machines that only one level has |
| `src/bridge.c` | main memory | the calls between the two banks of the rules |
| `src/view/` | bank 17 | rooms, figures, panel, texts |
| `src/tune.c`, `src/tune_note.asm` | main memory | the tunes |
| `src/game.h` | | the pages, and what the banks call |
| `tools/map/` | | the map of the tape, and the decoders of its pictures |
| `tools/art/` | | the programs that paint |
| `test/` | | the tests: `test/README.md` |

**The rules change the state and never the picture. The picture reads the state and never
changes it.** `src/rules/rules.h` names all of the state. It compiles on a computer too,
and `test/next/replay.sh` needs that: no Next header, no picture and no time in `src/rules/` and
`src/beasts/`.

**The level's block.** 37778 bytes of the tape are in pages 48 to 52. While the rules run,
the first 32K are in MMU0 to MMU3, and `AT(a)` is the byte that the original has at
address `a`. The tables of a level are read there, and some are changed there, as in the
original. `places.c` has their addresses for each level. The view uses the same slots for
pictures: `block_in()` brings the block back. The ROM is out, so a load first calls
`rom_in()`, and interrupts are IM 2.

**Faults of the original are kept**, with a comment at each.

**Time.** A pass of the rules is about 4 frames. `pass_times` has the length of a pass for
each room, in thousands of the original's T-states. `pass_shown` takes frames from that
until it is used up, and shows the actors between their last place and the new one on each
frame. At 60 Hz a frame counts for less.

**A room** is drawn once, on the hidden Layer 2 picture, from finished pictures. What the
original draws over the actors also goes to a depth map, one byte for each pixel.
`view_changes` looks at the same pictures after each pass, and draws those that changed.

**A figure** (`figure.c`) is put together on a canvas in RAM, on its own part of it. Where
the depth map has something nearer, its pixels go. Then its tiles of 16 x 16 go to the
sprites, while the beam is below the view. It is done again only when its picture changes,
or when it moves near something that can hide it. There is one set of 32 patterns: 9 for
the ninja, 15 for the guard or creature, 4 for each weapon. `blit_clear` uses the stack
pointer, so it switches interrupts off.

**The tune.** `tune_note.asm` moves the speaker at the same T-states as the original, at
3.5 MHz. Its code is its own, and must stay so. The time of each path is part of the
sound: a change must keep the times that its header gives.

**Colours.** `tools/art/look.py` has them all. Indexes 0 to 95 are the same everywhere: the
panel, the people, the small things. 96 to 223 belong to the level: 16 ramps of 8 shades.
A body has the indexes 16 to 31, and the sprite of a guard adds 16 or 32. Index 95 is no
colour: the blit makes the pixel under it darker. `looks.c`, which `tables.py` writes, has
the ground of each room and the pictures that are another material in one room.

**After a change to the art:** run the program in `tools/art/` that paints it (`paint.py`
the scenery, `figures.py` the rest, `screen.py` the title and the panel), then
`tools/masks.py make` and `check`. When a colour changes, write the palettes again with
`tools/masks.py palette`: `common` from a picture of `art/body`, `levelN` from one of
`art/sceneN`, `loading` from its screen. When `look.py` has other grounds or swaps, run
`tables.py`. `rooms.py` makes a sheet of all rooms of a level.

**After a change to the tables** in `tools/map/items.py`, run it: it writes
`gfx/pictures.json` and `src/view/shared.c`.
