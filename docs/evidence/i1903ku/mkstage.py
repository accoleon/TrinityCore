#!/usr/bin/env python3
"""mkstage.py GROUP.stage SPOTS OUT.stage COPIES: lone copies of the group's Rogue and Shaman on flat Tanaris spots. Name + target letter
(a 1, c 3, f 6, j 10) + copy letter. No runes, flasks or potions, as in the SimulationCraft inputs."""
import re, sys
src, spots, copies = open(sys.argv[1]).read(), iter(open(sys.argv[2]).read().split("\n")), int(sys.argv[4])
out = ["# The reference group's Subtlety Rogue and Elemental Shaman, alone on flat spots.", "", "defaults", "  goal none", ""]
for b in re.split(r"\n(?=bot |party )", src):
    m = re.match(r"bot (\S+) \S+ \S+ (Rogue|Shaman) ", b)
    if not m: continue
    body = [l for l in b.rstrip().split("\n") if not re.match(r"\s*(runes|\.bots give)", l)]
    for n in "acfj":
        for c in "abcdefgh"[:copies]:
            new = m[1][:7] + n + c
            out += ["\n".join(body).replace(m[1], new), "  at 1 " + next(spots), f"  .bots strategy {new} native", ""]
open(sys.argv[3], "w").write("\n".join(out))
