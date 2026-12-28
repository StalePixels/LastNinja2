# The original: what is where, and how it plays

The original is one tape file, `LNINJA2.TAP`. `tools/map/map.json` has an item for every byte of it. `tools/map/check.py` checks the map and decodes the pictures to `build/map/`.

Addresses are those of level 1 while it runs, in hexadecimal. The other levels have the same program at other addresses. `src/rules/places.c` has their tables, and `tools/map/scenery.py`, `people.py` and `creatures.py` have their pictures.

## The tape

| Offset | Bytes | What |
|---|---|---|
| 21 | 124 | the BASIC loader. It loads the screen and level 1, and starts 5E40 |
| 169 | 6912 | the screen: the title at the left, the panel round it |
| 7106 + 37803 × (level - 1) | 37778 | a level, loaded to 5E00 |

A level is the whole program with the data of that level. When a level is over, the program loads the next block. 29 bytes go from one level to the next, at F192: lives, the mode of the joystick, throwing stars, clock, score, a number of 2 bytes, and what the ninja has.

At its start, a level makes the table of the picture's lines at 5E00, turns the offsets of its scenery into addresses (F131), and makes tables for mirrored and moved bytes at 5B00 and 5C00. Nothing is packed and nothing is protected.

## Memory of a level

| Address | What |
|---|---|
| 5E22, 5E36 | the way of a guard round a thing |
| 5E6D, 5E71 | the reach of each weapon; what each blow does, by weapon and direction |
| 5EB1, 62BB | the coats of the guards of kind 1, and of the other kinds |
| 680B, 68FD | animations; which one belongs to each action |
| 6926 | movements by direction and action |
| 6C6A | the things of the panel |
| 7C75 | where a weapon is, by weapon, side and pose |
| 875D | texts |
| 8909, 88F7 | rooms with glints on the water, and their places |
| 8912 | the tune |
| 8A0A, 8A5C | guards; creatures |
| 9128 | what starts by itself, by room. The last byte of a record can be a flag of the game |
| 9160 | the four actors, 22 bytes each |
| 91B9, 91CA | the things to find |
| 9313 | what is drawn over the actors, by room |
| 997C, 9A9C, 9BB8, 9CA7, 9E92 | first places, exits, obstacles, zones and floors |
| A6C2 to C07D | poses and weapons. They are the same bytes in all levels |
| C07E, C09E | the rooms |
| CE6A, CEFA | the scenery: offsets, then the pictures |
| EA20 to FFFF | the picture that is put together. In the file there are leftovers of the authors, which nothing uses |

## Pictures

The view has 24 × 17 cells at the top left of the screen. It is black on white. Everything is drawn to a buffer of 28 bytes a row, 200 lines high, and the view is the part from column 4 and line 64 on.

**Scenery.** 2 bytes, then the rows from the top. In the first byte, bits 0 to 5 are the width in bytes, bit 7 says that each byte has an AND byte before it, and bit 6 says that the picture covers what is there. With neither, its bits are added. The second byte is the height in cells.

**A room** is a count, then 3 bytes for each picture: its number, with bit 7 when it is mirrored; the column, with bit 6 when it is hidden; the row in cells. They are drawn in this order. A thing that can be found is the last one.

**Over the actors.** For each room there are two lists of runs in the room's list. The runs of the first are always on top. Each run of the second has a line: an actor is behind it when the actor's own number is smaller or the same. That number is `sy + up` of the actor.

**People.** A pose is a number from 0 to 63. The two sides that show the back have 32 more. Each has two parts, the upper one first, and the lower one starts below it. A part has flags and width, its rows, then the bytes. With bit 3 of the flags, each byte of pixels has a byte after it that clears what is there. Bit 4: no picture, only rows. Bit 7: the bytes are mirrored now, because the original turns them round where they are. Bits 6 and 5: it starts at the actor's column, and not at the next one, for each of the two directions. A walk that goes backwards shows its 8 pictures in the other order.

A figure stands at any 4th pixel: `x = 8 × (sx / 8) + (sx & 4)`, less 32 for the view, and `y = sy - 64`.

**Guards** have the ninja's body, and a coat or head over it.

**Things of the panel** have the attributes of the Spectrum after their pixels.

## Time

Interrupts are off, and nothing paces the loop. A pass takes as long as its work, near 280,000 T-states of 3.5 MHz, so there are about 12 passes in a second. Each room has its own time, and a wait (6DD3) keeps them alike. `pass_times` in `src/main.c` has the times.

A pass, in this order: a thing that blinks; the keyboard; the ninja, his weapon, the guard, the guard's weapon; the drawing; the hand that takes a thing; clock, score, guards of the other rooms; death, or another room; then what starts by itself, and the keys H, J and Q.

## Actors

An actor has a size and a place on the ground, and a place in the picture. The ground's two directions are the slanted ones of the picture: `x = sx / 4 + sy + 2` and `y = sx / 4 - sy - 34`, in one byte.

`dir` is the movement: 0 to 7 are directions, clockwise from the upper right, and 8 and up are actions. `face` is the side, `dir / 2`. An actor that gets a direction which is not in front of him or behind him turns first.

**Actions**: 8, 9 and 10 climb, 11 leaps or falls, 12 to 14 are parts of a climb or a leap, 15 is death, 16 is a somersault, 17 draws a weapon, 18 and 19 are hits taken, 20 stands up again, 20 to 23 bend down to a height, 24 and up belong to a level.

**An animation** is a row of pictures. The last one has bit 7. When it also has bit 6, a weapon goes into the hand. A first byte with bit 7 is a head: how often it repeats, bit 5 when another one follows, bit 6 when the height is set and not added, then the height. In an attack the first byte has bit 6 and the picture that hits.

**The floor** of a room is a list of zones: y, x, half the height, half the width. Bit 7 of the third byte marks a way out. Bit 7 of the fourth ends the list. Obstacles are boxes. A thing with bit 6 can start its zone.

**Exits**: where he leaves the ground in a way out, the exit within 74 of him says which room comes, and where he stands there. 0xFF in place of the side is the end of the level.

When a way is blocked, a slanted direction becomes a straight one.

## Fights

A blow lands when the picture of the animation that hits shows, both are in one line with less than 2 between them, the distance is less than the weapon's reach (7 with nothing, 12 with sword or nunchaku, 16 with the staff), and the attacker looks that way. The table at 5E71 has two numbers for it: how much harm it adds, and how much strength it takes when the harm reaches the limit of the one who is hit. The ninja's limit is 9, and each guard has his own. Everybody starts with a strength of 22.

A guard who is beaten lies for 22 turns of 16 passes (8 for kind 2), then stands up with the strength 22, as often as his record says. In the other rooms this time runs on.

**A guard** comes to the ninja: along the longer way first, then the other. When both are blocked he goes round, with the tables at 5E22 and 5E36. When the ninja is near, he fights: each 8 passes he chooses a direction by chance, `(R | passes) & 7`. He takes the weapon that the ninja takes, when bit 7 of his flags says so. Bit 4: he throws stars when the ninja jumps and hits a lot from far. Bit 6: he walks up and down until the ninja is nearer than 24. Bit 5 (level 4): he keeps his place.

**Stars, bottles and balls** fly 3 steps in a pass, over water too, and beat whom they touch.

## Scores

| Points | For |
|---|---|
| 1500 | a room that he sees for the first time |
| 20 | a blow that takes strength |
| 250 | a guard or a creature |
| 5000 | a thing |
| 5000 | the end of a level |
| 15000 | the last enemy |

The table at 8FB3 has them, in BCD.

## Things

0 to 5 are weapons: none, sword, nunchaku, staff, stars, bottle. 6 is nothing, and 7 to 15 are things. 7 shows where things are: they blink when he comes in. 15 is a life. The stars are 6, and 3 more in level 5. In level 1 the nunchaku has two halves.

The clock of level 4, when he leaves it, is the number of the lock in level 6. A computer in level 5 shows it.

## What only one level has

| Level | |
|---|---|
| 1 | a man who throws balls and daggers, bees, a boat that the staff starts, a gate and its key, a hatch in the stage, water |
| 2 | a motorbike that comes when he is on the road, a drain that opens at times, a manhole |
| 3 | bats, gas flames that light the bottle, a crocodile that only the burning bottle beats, poison that stops him while he does not press the button |
| 4 | a panther and the drugged food, a truck, a lift and its card, a rail with current |
| 5 | a computer with the number, a fan that blows him back until a star hits it, a door, a helicopter that takes him up |
| 6 | the helicopter: he hangs from it until he presses the button; gas and its two switches, lamps, a safe with a lock, candles round the last enemy. He is beaten for good when all candles burn and he lies in their middle |

## Faults of the original that are kept

- In a room with no zones, a blocked slanted step looks for a zone in the ROM of the Spectrum. On a part of the ground he then stops, and does not go on along the wall.
- When he comes into a room as he is hit, he can jump to a place that comes from numbers in the ROM.
- After the last star is thrown, it does not turn.
- When he touches a thing after he touched an actor, what happens depends on a byte of the list of things.

## The tune

Two tempos, sounds of 4 bytes, the number of notes, then the notes. In a note, bits 0 to 5 are the sound, bit 6 the tempo, and bit 7 says that it slides. A sound has the periods of two tones, what a slide adds, and its length. Both tones move the same speaker, so what is heard is their mixture. `src/tune_note.asm` has the loop. There is no other sound.
