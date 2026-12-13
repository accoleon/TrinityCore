#!/usr/bin/env python3
"""Write one stage file of N copies of the w1.stage Nek'zali raid block (`# ---- nek raid na`), each under its own suffix.

usage: make_stage.py <w1.stage> <out.stage> <suffix>[,<suffix>...]

The block has no raid line: the 25 bots queue the raid finder through the `goal raiding` default and play wing 3316
(Nek'zali, then The Twin Fangs)."""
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
        for line in block:
            m = re.match(r"^bot (\S+)(.*)$", line)
            if m:
                base = m.group(1)[:-2]
                line = f"bot {base[:12 - len(sfx)]}{sfx}{m.group(2)}"
            f.write(line + "\n")
