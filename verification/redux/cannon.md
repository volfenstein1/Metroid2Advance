# Stable beam cannon (GitHub issue #2)

Advance retains the starting cannon artwork when returning from missiles to
any beam. Both suits use the same starting two tiles. Select, R release and
pause-menu beam selection restore World bank 6 `$43A0–43BF`, rather than the
different replacement artwork at `$4000–401F`. Diagonal and ledge poses use
the starting horizontal muzzle at `$43B0`. Missile artwork is unchanged.
The faithful and centered Redux cartridges keep the original behavior.

## Confirmed source evidence

World `00:2212` toggles missiles; the beam path uses the graphics descriptor
at `00:2249`. That descriptor selects bank 6 `$4000`, destination `$8080`,
length 32. The starting suit sheet is at `06:4320`, with cannon tiles 8 and 9
at `$43A0`. Both suit sheets have identical cannon tiles, which differ from
the standalone beam replacement. The Advance translator redirects that
specific descriptor's source while in gameplay. R release and pause equipment
use the same source directly. The cartridge data and faithful translation are
unchanged.

## Regression and validation

`make -C gba -j4 check-cannon` boots fresh native files and uses controlled
inventory fixtures for Power/Varia and all five beams. It checks Select,
R press/release and pause-menu re-equipping, comparing the original World suit
bytes and the uploaded native 4bpp tiles before and after each round trip.
It also requires the missile tiles and uploaded picture to change while active.
The previous cartridge fails the restoration check. This fixture does not claim
that Varia or the extra beams were collected at the ship.

The ledge pixel check independently reads the original World muzzle at `$43B0`
for beam mode and `$4030` for missiles. Advance's broader replay covers the
standing cannon pixels, diagonal aiming, ledges, SRAM and patch combinations.

The final `check-wide check-redux check-patches` run passed in 77.728 s.
It includes all four cannon configurations, standing and ledge pixels,
diagonal aiming, 639,496 terrain samples, SRAM cold boots and both patch
stacking orders. Advance SHA-256:
`e85e82b48c75dbd2b396bf8ae4c8f8c4ba844debbc31a9ea61454ad7fb45622e`.

Development initially retained the old ledge expectation and selected the
suit fallback palette for the plain cannon tiles. The ledge check now reads
the starting World tip, while the renderer retains its existing cannon
material palette. Both pixel checks pass without reducing their coverage.
Measured development/check timings and the unchanged faithful checksum are
recorded in PROJECT_LOG.md.
The full campaign replay was stopped at the user's request; this minor fix
uses relevant checks, with a new release deferred.
