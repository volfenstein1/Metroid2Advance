# Gunship Arrival flicker correction

The optional arrival had two one-frame flashes. On input update 3, the first
room became visible before scenery preparation published its scroll: 1,957 gold
hull pixels appeared ahead of the descent. On update 170, gameplay cleared
`arrival_frame` while the arrival layer was still displayed. Message-window
writes then replaced the ship scroll, moving the hull upward for one frame.

The renderer now publishes scenery before revealing the first room and latches
the displayed arrival phase at VBlank. Window writes, layer selection and sprite
priority use that displayed phase until the next VBlank. Arrival maps are
initialized on entry rather than rebuilt while the same early gameplay update
spans multiple display frames.

`arrival.c` checks every early frame for the premature hull and compares every
gold hull pixel on updates 162–180 across the handoff. Both assertions fail on
the preceding playtest (updates 3 and 170 respectively). The corrected arrival
and all-options builds pass, including the existing descent, lift, boot contact,
input lock, pause/resume, both roof exits, hatch jump and occupied-slot Continue
checks. The reconstructed BPS-plus-IPS cartridge is byte-identical to the linked
arrival cartridge and passes the same check. `replay.c` is unchanged.

[Updated emulator capture](gunship-arrival.gif)

## Reproduction

```sh
make -C gba -j4 check-arrival
make -C gba -j4 check-wide check-patches
make -C gba -j4 CORRECT_SCX=1 check
```

Apply the rebuilt `releases/playtest/Advance-playtest.bps` to World, then apply
`releases/playtest/Gunship-arrival.ips`. These are a matching pair, packaged as v1.2.1. Rebuild from World with the
v1.2.1 base and apply v1.2.1 add-ons when upgrading from v1.2.0.

## Verification results

The Advance and patch suites passed in 123.632 s, including the World
comparison, SRAM cold boots and all 120 five-add-on orders. The final focused
arrival check took 2.330 s; the all-options check 4.365 s; the applied-patch
check 2.403 s; and the capture replay 4.583 s. Development elapsed time was
164.399 s, including earlier builds, diagnosis and focused iterations; this
partly overlaps the final focused check. Initial reading and later documentation
were not timed. The full faithful campaign suite is still running. Physical
GBA verification remains untested.

The arrival ROM SHA-256 is
`d70ede996f8318fa27118aefdc1bf35d262e1598be4099e9c0222ea4dedc7dcc`.
The rebuilt faithful ROM matches the archived Build 48 hash
`2b2fcb98170417718333361655e3edc2dfcdd6da401319602d21840c5b5f4f82`.
