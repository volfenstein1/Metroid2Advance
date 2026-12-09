"""Reconstruct the current Advance cartridge and verify both IPS stacking orders."""
from pathlib import Path
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

world, base_patch, ledge, beep = map(Path, argv[1:])
build = Path("build")

with TemporaryDirectory() as temp:
    def apply(source, patch, name, suffix):
        output = Path(temp) / (name + ".gba")
        run(["flips", "--apply", patch, source, output], check=True)
        reference = build / ("metroid2-wide" + suffix + ".gba")
        if output.read_bytes() != reference.read_bytes():
            raise SystemExit(f"{name} differs from {reference}")
        return output

    base = apply(world, base_patch, "base", "")
    with_ledge = apply(base, ledge, "ledge", "-ledge")
    with_beep = apply(base, beep, "beep", "-slow-beep")
    apply(with_ledge, beep, "ledge-then-beep", "-both")
    apply(with_beep, ledge, "beep-then-ledge", "-both")
print("World-to-base, each add-on and both stacking orders matched the linked ROMs.")
