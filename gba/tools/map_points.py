"""Index the World spawn list by the screen and save flag of each map marker."""
import re
import sys
from pathlib import Path

items = {
    "ENERGY_TANK": "ENERGY TANK", "MISSILE_TANK": "MISSILE TANK",
    "BOMB_ORB": "BOMBS", "VARIA_ORB": "VARIA SUIT", "ARACHNUS_ORB": "SPRING BALL",
    "HIGH_JUMP_BOOTS_ORB": "HI JUMP", "SCREW_ATTACK_ORB": "SCREW ATTACK",
    "SPACE_JUMP_ORB": "SPACE JUMP", "SPIDER_BALL_ITEM": "SPIDER BALL",
    "PLASMA_BEAM_ORB": "PLASMA BEAM", "ICE_BEAM_ORB": "ICE BEAM",
    "SPAZER_ORB": "SPAZER", "WAVE_BEAM_ORB": "WAVE BEAM",
}
# Several Metroids evolve after spawning. The initial actor still owns the
# permanent spawn number. Stingers, eggs and discarded husks are separate actors.
hunts = {"METROID_1", "METROID_2", "ALPHA_1", "ALPHA_2", "GAMMA_1", "ZETA_1", "OMEGA_1"}
out = []
seen_missiles = set()
for bank, screen, body in re.findall(r"^enemyBank([9A-F])_([0-9A-F]{2}):(.*?)(?=^enemyBank|\Z)",
                                      Path(sys.argv[1]).read_text(), re.M | re.S):
    for flag, actor, x, y in re.findall(r"db \$([0-9A-F]{2}), SPRITE_(\w+), \$([0-9A-F]{2}), \$([0-9A-F]{2})", body):
        if actor in items or actor in hunts:
            kind = "HUNT" if actor in hunts else "ITEM"
            if actor in {"ICE_BEAM_ORB", "WAVE_BEAM_ORB", "SPAZER_ORB", "PLASMA_BEAM_ORB"}:
                kind = "SITE_" + actor.split("_")[0]
            elif actor == "ENERGY_TANK":
                kind = "TANK"
            elif actor == "MISSILE_TANK":
                # Both placements sharing a spawn flag disappear on pickup.
                kind = "ITEM" if (bank, flag) in seen_missiles else "MISSILE"
                seen_missiles.add((bank, flag))
            label = items.get(actor, "METROID")
            out.append(f'{{{int(bank,16)-9},0x{screen},0x{flag},{kind},0x{x},0x{y},"{label}"}},')
Path(sys.argv[2]).write_text("\n".join(out)+"\n")
