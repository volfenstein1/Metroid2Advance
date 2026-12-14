Enemies now stay on the correct side of the screen when Samus turns quickly. This fixes the first-cave frog reappearing at the opposite edge during camera reversals, including with Heavy Physics enabled.

### Installation

1. Apply **Metroid-II-Advance-v1.2.2.bps** to an unmodified Game Boy copy of *Metroid II: Return of Samus (World)* with Floating IPS or [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/). The input is 262,144 bytes with MD5 `9639948ad274fa15281f549e5f9c4d87`.
2. Save the output with a **.gba** extension. The base is 2,111,692 bytes with SHA-256 `e566d288cd7fe5f502ee86c0776686937bd1d8c56e2ff1485bcb1da8d164624f`.
3. Apply any v1.2.2 IPS add-ons to that GBA, one at a time: **Gunship Arrival**, **Heavy Physics**, **Projectile Effects**, **Ledge Hang**, and **Slower Low-Health Beep**. Any combination and order is supported.

When upgrading from an earlier release, rebuild from World with the v1.2.2 base patch and reapply your chosen v1.2.2 add-ons. Use **SHA256SUMS** to verify the downloaded patches.

### Verification

The fresh-file regression checks enemy state, visible pixels and reentry at the correct edge on Heavy Physics and combined builds. It reproduces the failure on the preceding build. The Advance and patch suites passed. The versioned downloads reconstructed every add-on combination and all 120 five-add-on orders; reconstructed cartridges also passed the enemy regression and all-options Arrival checks. The full independent World/native campaign suite passed for the fix with the unmodified replay code, including pixels, state, SRAM cold boots and endings. Physical GBA verification remains untested. [Fix and verification](https://github.com/volfenstein1/Metroid2Advance/blob/v1.2.2/verification/redux/enemy-edge-turn.md) · [Screenshots and controls](https://github.com/volfenstein1/Metroid2Advance/blob/v1.2.2/README.md)
