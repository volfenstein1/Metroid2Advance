Gunship Arrival now plays without the one-frame hull flashes at the start of the descent and when the lift returns control to Samus. The gameplay minimap also uses the pause map’s blue rooms, green passages and black background.

### Installation

1. Apply **Metroid-II-Advance-v1.3.0.bps** to an unmodified Game Boy copy of *Metroid II: Return of Samus (World)* with Floating IPS or [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/). The input is 262,144 bytes with MD5 `9639948ad274fa15281f549e5f9c4d87`.
2. Save the output with a **.gba** extension. The base is 2,110,744 bytes with SHA-256 `ae2a2ba0a059b2666c0a6303e217061e1516396e07db80f656df3dbd6eaf6296`.
3. Apply any v1.3.0 IPS add-ons to that GBA, one at a time: **Gunship Arrival**, **Heavy Physics**, **Projectile Effects**, **Ledge Hang**, and **Slower Low-Health Beep**. Any combination and order is supported.

When upgrading from v1.2.0, rebuild from World with the v1.3.0 base patch and reapply your chosen v1.3.0 add-ons.

### Verification

The arrival-only, all-options and reconstructed-patch cartridges passed the fresh-file descent, hatch lift, roof controls and Continue checks. The new pixel assertions reproduce both flashes on the preceding build and pass on this release. The Advance and patch suites passed, including every add-on combination and all 120 five-add-on orders. [Fix and verification](https://github.com/volfenstein1/Metroid2Advance/blob/v1.3.0/verification/redux/arrival.md) · [Screenshots and controls](https://github.com/volfenstein1/Metroid2Advance/blob/v1.3.0/README.md)
