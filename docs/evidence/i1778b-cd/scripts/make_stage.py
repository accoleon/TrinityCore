#!/usr/bin/env python3
"""Write one stage file of N copies of the w1.stage Nek'zali raid block (`# ---- nek raid na`), each under its own suffix.

usage: make_stage.py <w1.stage> <out.stage> <suffix>[,<suffix>...]

Each copy ends in a `raid` block of its 25 bots: with `goal raiding` the raid queues the raid finder through its leader
after the stage ends (`finder 3316` refuses it: the wing is locked for the second Restoration Druid by item level) and
plays wing 3316 (Nek'zali, then The Twin Fangs)."""
import re
import sys

src, out, sfxs = sys.argv[1], sys.argv[2], sys.argv[3].split(",")
lines = open(src).read().splitlines()
start = lines.index("# ---- nek raid na") + 1
end = lines.index("# ---- nek raid nb")
block = lines[start:end]
with open(out, "w") as f:
    f.write("defaults\n  goal raiding\n\n")
    for sfx in sfxs:
        f.write(f"\n# ---- nek raid {sfx}\n")
        names = []
        for line in block:
            m = re.match(r"^bot (\S+)(.*)$", line)
            if m:
                base = m.group(1)[:-2]
                name = f"{base[:12 - len(sfx)]}{sfx}"
                names.append(name)
                line = f"bot {name}{m.group(2)}"
            f.write(line + "\n")
        f.write("\nraid " + ",".join(names) + "\n")
