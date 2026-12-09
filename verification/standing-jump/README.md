# Game Boy reference build and landing-site jump

The [recorded trace](expected.csv) covers the first controllable frame of a new game and one standing jump from the spawn position. It was captured from the World ROM with libmgba 0.10.5 in DMG mode. The same input sequence on the M2RoS rebuild reproduces every row.

## Rebuild the reference

From the project root, use RGBDS 1.0.4 on `PATH` and Python 3.13.5. Set `M2_PYTHON` to the interpreter path if it is outside `PATH`. The extractor regenerates local assets in the reference checkout.

```sh
(
    set -eu
    cd references/M2RoS
    "${M2_PYTHON:-python3.13}" -B extract.py
    "${M2_PYTHON:-python3.13}" -B build.py
    cmp Metroid2.gb out/M2RoS.gb
    sha256sum out/M2RoS.gb out/M2RoS.sym
)
```

| Output | SHA-256 at M2RoS revision `031aea3` |
| --- | --- |
| `out/M2RoS.gb` | `3080bcc2eb9965de463f5f4e02f0dabbb13b060e1654a18da8b50948c10af4a6` |
| `out/M2RoS.sym` | `6043bb359a34568bbc8b446cca79095f657e89ab066564df894a1bf7f3df5524` |

## Replay the jump

Run from the project root with a C compiler and the libmgba development headers and library. The recorder writes its CSV to standard output. It captures the emulator state just before control becomes available, runs the sequence, restores that state, and checks every row on replay.

```sh
(
    set -eu
    work=$(mktemp -d)
    test_dir=verification/standing-jump
    cc -std=gnu11 -O2 "$test_dir/capture.c" -lmgba -o "$work/capture"
    "$work/capture" 'roms/Metroid II - Return of Samus (World).gb' > "$work/world.csv"
    "$work/capture" references/M2RoS/out/M2RoS.gb > "$work/rebuild.csv"
    diff -u "$test_dir/expected.csv" "$work/world.csv"
    diff -u "$work/world.csv" "$work/rebuild.csv"
)
```

Frame 1 is the first emulator frame after a cold reset with an empty save and the boot ROM skipped. Inputs are set before running a frame and RAM is sampled afterward. All values in the CSV are decimal.

| Frames | Input | Observation |
| --- | --- | --- |
| 1–509 | Start on 180 only | A new file opens. At the end of 509, Samus faces forward at X 1608, Y 2004 and the appearance timer reads 1. |
| 510 | Up | The timer reaches zero and Samus stands. A separate one-frame Up press on 509 left her facing forward. |
| 511–522 | A | Jump start begins on 511. Samus reaches Y 1994 on 515. X stays at 1608. |
| 523–530 | Released | Samus returns to Y 2004 with standing pose on 529 and stays there on 530. |

`keys` records the supplied button mask and `joypad` records what the game read at `$FF80`. The X and Y columns combine each pixel byte with its screen byte at `$FFC2–$FFC3` and `$FFC0–$FFC1`. The other columns read pose at `$D020`, game mode at `$FF9B`, and the appearance timer at `$D066–$D067`. Compare both position and pose when checking landing. The original briefly reports standing at the top of this jump on frame 516.
