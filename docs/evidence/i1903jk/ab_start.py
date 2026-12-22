#!/usr/bin/env python3
"""ab_start.py SLICE LETTERS SECONDS DUMMIES DMGPCT HURTPCT [batches.json]: switch each party's batch of talents off, spawn its dummies, start the damage.

Parties take the plan base,base,1,2,3,4 in letter order, repeated.
"""
import json, subprocess, sys, pathlib
sl, letters, secs, n, dmg, hurt = sys.argv[1:7]
B = json.load(open(sys.argv[7] if len(sys.argv) > 7 else pathlib.Path(__file__).with_name("batches.json")))
names = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
plan = (["base", "base"] + sorted(B)) * 9
entry = int(sys.argv[8]) if len(sys.argv) > 8 else 225982
switch = "noswitch" not in sys.argv
con = lambda line: subprocess.run(["/home/accoleon/wowmidnight/tools/observe/observe", sl, "console", line], capture_output=True, text=True).stdout.strip().split("\n")[-1]
for s, b in zip(letters, plan):
    if b != "base" and switch:
        for bot in names:
            ids = B[b].get(bot, [])
            if ids:
                r = con(f"bots talentswitch {bot}{s} off {','.join(map(str, ids))}")
                if "still" in r or not r.endswith("not found:"):
                    print(bot + s, r)
for s, b in zip(letters, plan):
    con(f"bots dummies Viadok{s} {n} {entry} 3 {secs} {dmg}")
    for bot in names:
        con(f"bots hurt {bot}{s} {hurt} {secs}")
    print(s, b)
