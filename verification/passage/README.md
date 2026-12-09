# Ship to first passage and back

The native GBA cartridge accepts normal controls from the title through the landing site and first cave. The [route](route.txt) walks east, jumps over the surface slopes, fires two beam shots in the cave, turns before the next shaft and returns to Samus’s original spawn coordinates.

## Run the comparison

First [rebuild the World reference](../standing-jump/README.md#rebuild-the-reference). From the workspace root, run the following with GNU Make, Clang/LLD, llvm-objcopy, RGBDS, Python, a host C compiler and libmgba development files installed.

```sh
make -C gba -j4 check
```

The [comparison program](compare.c) boots the local World ROM and the native cartridge independently in libmgba. It presses Start at the same title-screen game-clock value and waits until each game reaches the ship with the appearance timer at 1. The table uses the World recording’s frame numbers. The GBA title and loading screens take a different number of display frames before this anchor.

Each subsequent input lasts the same number of **display frames** on both machines. The comparison reads Samus’s world and screen coordinates, pose, facing, camera, level bank, door direction, script, game mode, appearance timer, latched input, game clock and active projectile data. It compares all 160 × 144 pixels of the Game Boy image with the GBA viewport at (40, 8), using the four original grayscale levels. Both the [standing jump](../standing-jump/expected.csv) and the route replay begin from a fresh file.

| World frame | Event | Expected result |
| --- | --- | --- |
| 509 | Ship before first input | Samus faces forward at (1608, 2004) in bank `$0F`. |
| 905 | Leave the surface | Door script `$01DF` starts scrolling right. |
| 1000 | Cave entry | Samus enters bank `$0A` at (1011, 1156). |
| 1045 | First responsive cave frame | A test release is read on this frame. The same release one frame earlier is ignored. |
| 1156 and 1753 | Beam shots | A normal beam appears in the first projectile slot on each press. |
| 1825 | Far end of the run | Samus reaches (2143, 1171) and turns left on the next input. |
| 2664 | Leave the cave | Door script `$00D6` starts scrolling left. |
| 2759 | Surface entry | Samus enters bank `$0F` at (2048, 1909). |
| 2804 | First responsive surface frame | The release probe is ignored on 2803 and accepted on 2804. |
| 3216 | Back at the ship | Samus stands at (1608, 2004). |

With libmgba 0.10.5, all 22 standing-jump samples and all 2,708 round-trip samples match in gameplay state and displayed pixels. The two control-release probes branch from temporary emulator states and restore them before the recorded route continues. The milestone 3 clean build reproduced the 723,320-byte GBA cartridge, SHA-256 `b71118f2d8f0bf75b7401be8ac2551855dc864c7c759b93f071e29900cb8da00`. Physical GBA verification is pending.

## Implementation notes

[The translator](../../gba/tools/translate.py) uses RGBDS to locate instructions after macro expansion and the verified ROM to resolve their operands. It emits C basic blocks that Clang compiles for the GBA’s ARM7TDMI. Original tables and level data retain their addresses in a local generated data image. The build clears recompiled instruction bytes in that image. The first-hunt build also translates the sound sequencer and keeps its music tables.

Two details of the original affect this replay.

- Enemy updates check the Game Boy scanline deadline between actors. Processing one extra enemy can advance a hopper early and alter Samus’s movement later in the cave. The native clock tracks instruction costs up to the display reads and preserves the polling intervals used to access tile data.
- The VBlank transition handler at `00:2B8F` skips sprite DMA, but `executeDoorScript` at `00:239C` requests DMA immediately after its frame wait. Applying that transfer when requested reproduces Samus’s pose on the first frame of each crossing. [Original routines](../../references/M2RoS/SRC/bank_000.asm)

The [first-hunt comparison](../first-hunt/README.md) extends this route to combat, sound, quake progression and a battery save.
