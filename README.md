# Last Ninja 2 Enhancer

The Spectrum game Last Ninja 2, by System 3, on the ZX Spectrum Next, in 256 colours, with hardware sprites and a new picture on every frame. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title"> <img src="docs/screenshots/park.png" width="256" height="192" alt="A fight in the park"> <img src="docs/screenshots/house.png" width="256" height="192" alt="A fight in the house">

The game reads the levels, the pictures' shapes, the texts and the tunes from the original tape file, `LNINJA2.TAP`. It downloads the file when it is not on the card and the Next has WiFi. Without WiFi, put the file beside the program.

All six levels are here, with the same rooms, guards, creatures, things and puzzles, at the original's speed.

## Get the game

The game is on SPUN, the Next's package manager: [Last Ninja 2 Enhancer](https://spun.nextbestnetwork.com/catalogue/q5tkbe). On a Next with SPUN:

```
.spun get q5tkbe
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/q5tkbe/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/last_ninja_2](https://www.stalepixels.com/dev/spooge/last_ninja_2/).

## Play

Open `LastNinja2.nex` in the NextZXOS Browser. The game needs no more than 1 MB.

| | |
|---|---|
| Joystick | Kempston, or the keys 1 to 5 (left, right, down, up, button), or 6 to 0 |
| P | bend down and take a thing |
| SPACE | the next weapon |
| ENTER, CAPS SHIFT | the next thing in the hand, the one before |
| J | another mode: what the joystick's directions mean in the slanted rooms |
| H | the tune, until the button |
| Q | give up this life |

With the button down, each direction is a blow, a kick, or a guard. Press the button while he walks, and he makes a somersault. To throw a star or a bottle, choose it as the weapon, then press the button and up.

At the end of a level the game asks if you are ready: Y goes on, N goes back to the room.

The yellow spiral is your power, and the red one is the enemy's.

## Build

You need Docker, git, make and Python 3.9 or later.

```
git submodule update --init
make release
```

This gives `build/release/LastNinja2.nex`. The build does not need the tape file. The tools for the pictures do: they read it in `original/`.

## How it is made

- [docs/map.md](docs/map.md): what is in the original, and how the game plays.
- [AGENTS.md](AGENTS.md): how this program works, for a change.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

Nothing of the original is in this repository or in the program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
