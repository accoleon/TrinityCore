#!/usr/bin/env python3
"""Write one stage file holding a stage file's roster once per suffix (the `--suffix` name rule: the base name is cut
so base and suffix stay within 12 characters). Also renames the members of a `raid`/`party` line and the bot of a `.bots give` line. Usage: multi_suffix.py <in.stage> <out.stage> <suffix> [<suffix> ...]"""
import re
import sys

src, out, suffixes = sys.argv[1], sys.argv[2], sys.argv[3:]
lines = open(src).read().splitlines()
head, bots = [], []
for i, line in enumerate(lines):
    if line.startswith("bot ") or line.startswith("# reference-player"):
        bots = lines[i:]
        break
    head.append(line)
with open(out, "w") as f:
    f.write("\n".join(head) + "\n")
    for sfx in suffixes:
        f.write(f"\n# ---- suffix {sfx}\n")
        for line in bots:
            m = re.match(r"^bot (\S+)(.*)$", line)
            if m:
                name = m.group(1)[: 12 - len(sfx)] + sfx
                line = f"bot {name}{m.group(2)}"
            r = re.match(r"^(raid|party) (\S+)(.*)$", line)
            if r:
                names = ",".join(n[: 12 - len(sfx)] + sfx for n in r.group(2).split(","))
                line = f"{r.group(1)} {names}{r.group(3)}"
            line = re.sub(r"^(\s*\.bots give )(\S+)", lambda g: g.group(1) + g.group(2)[: 12 - len(sfx)] + sfx, line)
            f.write(line + "\n")
