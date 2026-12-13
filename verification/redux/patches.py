"""Reconstruct Advance and verify that the optional IPS patches commute."""
from itertools import permutations
from pathlib import Path
from subprocess import run
from sys import argv
from tempfile import TemporaryDirectory

world, base_patch, ledge, beep, heavy, projectile_fx, arrival = map(Path, argv[1:])
build = Path("build")
options = {"ledge": ledge, "beep": beep, "heavy": heavy, "projectile-fx": projectile_fx, "arrival": arrival}


def suffix_for(selected):
    ending = {
        (False, False): "",
        (True, False): "-ledge",
        (False, True): "-slow-beep",
        (True, True): "-both",
    }["ledge" in selected, "beep" in selected]
    return ("-heavy" if "heavy" in selected else "") + ending + (
        "-projectile-fx" if "projectile-fx" in selected else "") + ("-arrival" if "arrival" in selected else "")


with TemporaryDirectory() as temp:
    def apply(source, patch, name, suffix):
        output = Path(temp) / (name + ".gba")
        run(["flips", "--apply", patch, source, output], check=True)
        reference = build / ("metroid2-wide" + suffix + ".gba")
        if output.read_bytes() != reference.read_bytes():
            raise SystemExit(f"{name} differs from {reference}")
        return output

    outputs = {(): apply(world, base_patch, "base", "")}
    for size in range(1, len(options) + 1):
        for order in permutations(options, size):
            outputs[order] = apply(outputs[order[:-1]], options[order[-1]],
                                   "-then-".join(order), suffix_for(order))
print("World-to-base and all orders of the five add-ons matched the linked ROMs.")
