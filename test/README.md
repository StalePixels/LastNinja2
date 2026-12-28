# Tests

The tape must be in `original/`. The tests take these from the shell:

| Variable | |
|---|---|
| `NINJA_HARNESS` | the folder of pinesy-harness, for the tests in the emulator |
| `NINJA_BUILD` | the build to test: `release` (the default) or `debug` |

`PINESY_HARNESS_IMAGES` and `PINESY_HARNESS_RUNS` say where the harness puts its card images and results.

- `next/replay.sh LEVEL SEED SECONDS` plays the NEX in the emulator with keys by chance, does each pass again on this computer, and compares the two. It finds a fault of the compiler or of the banks.
- `next/stage.sh NAME "STEPS" SECONDS TIME ...` sets up a scene in the emulator and saves a picture at each TIME to `build/test/NAME.png`. `next/stage.lua` lists the steps. This one shows a fight in level 5:

  ```
  test/next/stage.sh fight "0 level 5;14 down 5;14.4 up 5" 22 16 18 20
  ```

  With the step `log`, each frame has a line with the number of pictures so far: two lines with the same number are a picture that came late.
- `boot/boot.scn` is a scenario of the harness for the start-up alone. It needs `LASTNINJA`, the full path of this project.

`python3 tools/map/check.py` checks the map of the tape.
