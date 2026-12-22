"""One solo Brewmaster per talent build: the reference tank's gear, a logged player's talents, its own spot.
usage: mkbrew.py den-key24.stage REPORTS_DIR SPOTS.txt OUT.stage SUFFIX [BUILD ...]"""
import re, sys, math, pathlib
src = open(sys.argv[1]).read(); block = src[src.index("\nbot Viadok") + 1:src.index("\nbot Kukokarn")].rstrip().split("\n"); suffix = sys.argv[5]
B = {'ref': None, 'keg': 'ztr6VAcY9aX3KwZd', 'weave': 'WyN9CwL1PvZx8kja', 'tranquil': 'Z4g1p6aW3QGHYPAC', 'strikes': 'crFWApNTY3KJ2gyk', 'resolve': '7jMntRWcdq4GV8rD', 'awaken': '8c9z2WrXVZ67txHj', 'flames': 'DNhn1cTJA29KxVak', 'wind': '2NXkJTGBFzgDv8My', 'passion': 'AK3ZtGj2YwdxbT1f', 'fuel': 'kvLrzg8KaYhxctBR'}
spots = []
for l in open(sys.argv[3]).read().split("\n")[1:]:
    f = l.split()
    if len(f) == 4 and all(math.dist(map(float, f[:2]), s[:2]) > 160 for s in spots): spots.append((float(f[0]), float(f[1]), float(f[2])))
out = ["defaults", "  goal none", ""]
for i, k in enumerate(sys.argv[6:] or B):
    name = "Br" + k + suffix; x, y, z = spots[i]
    lines = [l.replace("Viadok", name) for l in block if "keystone" not in l]
    if B[k]:
        t = re.search(r"Monk Brewmaster 90\n(?:  .*\n)*?  talents (\S+)", (pathlib.Path(sys.argv[2]) / (B[k] + ".stage")).read_text()).group(1)
        lines = ["  talents " + t if l.startswith("  talents") else l for l in lines]
    out += [lines[0], f"  at 1 {x} {y} {z + 0.5}"] + lines[1:] + [""]
open(sys.argv[4], "w").write("\n".join(out) + "\n")
