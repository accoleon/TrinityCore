#!/usr/bin/env python3
"""Write wing-<w>.stage, lowgear-<w>.stage and logout-<w>.stage for each wave suffix (m n o p) from the x wave's block of
i1778b-cd/wing-x.stage and i1778b-cd/lowgear-x.stage, and copy them to the slice's stage directory."""
import re
import shutil
import subprocess
import sys

R = "/home/accoleon/wowmidnight/stacks/active/i1778e/tree/docs/evidence"
D = "/home/accoleon/wowmidnight/stacks/active/i1778e/stage"
S = R + "/i1778b-cd/scripts"
x = open(R + "/i1778b-cd/wing-x.stage").read().splitlines()
src = ["# ---- nek raid na"] + x[5:526] + ["# ---- nek raid nb"]
open("/tmp/w1src.stage", "w").write("\n".join(src) + "\n")
for w in sys.argv[1:]:
    sfx = ",".join(w + c for c in "abcde")
    subprocess.check_call(["python3", S + "/make_stage.py", "/tmp/w1src.stage", f"{R}/i1778e/wing-{w}.stage", sfx])
    low = re.sub(r"^(bot \w+)x([a-e]) ", lambda m: m.group(1) + w + m.group(2) + " ", open(R + "/i1778b-cd/lowgear-x.stage").read(), flags=re.M)
    open(f"{R}/i1778e/lowgear-{w}.stage", "w").write(low)
    subprocess.check_call(["python3", S + "/make_logout.py", f"{R}/i1778e/wing-{w}.stage", f"{R}/i1778e/logout-{w}.stage"])
    for k in ("wing", "lowgear", "logout"):
        shutil.copy(f"{R}/i1778e/{k}-{w}.stage", D)
