# Beam screenshots

These baseline beam screenshots show actual mGBA framebuffers from the captured Advance
development cartridge, SHA-256
`fb984ecb2c50b8ec70cc7be8992f0ce785dd260c0d8e39326c6b96259d00728a`.
For the optional trails and the Ice impact, see the [README effects gallery](../../README.md#beam-effects).

Each baseline image is the full 240 × 160 display enlarged 2× with nearest-neighbor
sampling. No projectile pixels were edited.

The capture fixture boots a fresh file for each beam, steps right from the
gunship, crouches, and holds L for upward diagonal aim. It equips weapon IDs
0–4 through `$D04D` and `$D055` and clears the firing cooldown at `$D08A`.
It then presses L+B and captures after 16 further frames holding L. This
isolates the visual comparison; it is not evidence of collecting these beams
at the landing site. The fixture checks that a projectile of the requested
type is still active before writing each image.

From the repository root, with the current Advance cartridge already built:

```sh
cc -std=gnu11 -O2 -Wall -Wextra verification/redux/capture-beams.c verification/replay.c -lmgba -o /tmp/capture-beams
/tmp/capture-beams gba/build/metroid2-wide.gba /tmp > /tmp/beam-capture.log 2>&1
python3 - <<'PY'
from PIL import Image
for name in ('power', 'ice', 'wave', 'spazer', 'plasma'):
    image = Image.open('/tmp/beam-' + name + '.ppm')
    image.resize((480, 320), Image.Resampling.NEAREST).save(
        'verification/redux/beam-' + name + '.png')
PY
```

All five fixture captures completed. The images were visually reviewed and
the README links checked. Gameplay code was unchanged for this gallery;
the Advance suite result remains the preceding ice-palette verification.
Capture and documentation work were not fully timed.
