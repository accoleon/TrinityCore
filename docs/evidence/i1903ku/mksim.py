#!/usr/bin/env python3
"""mksim.py GROUP.stage OUTDIR SECONDS: one SimulationCraft input per staged damage dealer (Rogue, Shaman) and target count, with the
stage's gear and talents, alone, no raid buffs, no consumables."""
import re, sys
src, out, secs = open(sys.argv[1]).read(), sys.argv[2], sys.argv[3]
for b in re.split(r"\n(?=bot |party )", src):
    m = re.match(r"bot (\S+) (\S+) \S+ (Rogue|Shaman) (\S+) 90", b)
    if not m: continue
    name, race, cls, spec = m.groups(); tal = re.search(r"talents (\S+)", b)[1]
    gear = [re.sub(r"\s+#.*", "", l.strip()) for l in b[b.index("  gear"):].split("\n")[1:] if re.match(r"\s{4}\w+=,id=", l)]
    for n in (1, 3, 6, 10):
        L = [f'{cls.lower()}="{spec}"', "level=90", f"race={race.lower()}", f"spec={spec.lower()}", f"talents={tal}", "potion=disabled", "flask=disabled", "food=disabled",
             "augmentation=disabled", "temporary_enchant=disabled"] + gear
        L += ["", "optimal_raid=0", f"max_time={secs}", "vary_combat_length=0", "iterations=600", "threads=4", "fight_style=Patchwerk", "deterministic=1"]
        L += [f"enemy=e{i}\nlevel=90" for i in range(n)]
        L += [f"json2={out}/{spec.lower()}-{n}.json", f"output={out}/{spec.lower()}-{n}.txt"]
        open(f"{out}/{spec.lower()}-{n}.simc", "w").write("\n".join(L) + "\n")
