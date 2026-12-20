#!/usr/bin/env python3
"""The staged walk's pulls against the retail packs: each retail pack of packs-24.tsv (2+ spawns) is 'together' when all
its spawns the walk killed died in one pull (the Group.pull.kill rows between two Group.pull.pull rows: the kill
rows' bot logs the pull's cleared row after its kills), else 'split'.

  telemetry <slice> timeline <bot> --kind '^Group\\.pull\\.(kill|pull)' --limit 0 --full --since T | walk_packs.py packs-24.tsv
"""
import json
import re
import sys

packs = []
for l in open(sys.argv[1]):
    a = l.rstrip("\n").split("\t")
    if len(a) >= 4 and ";" in a[1]:
        packs.append((a[0], [m.split()[0] for m in a[1].split("; ")], a[1]))
pull, where, n = 0, {}, 0
for l in sys.stdin:
    m = re.search(r"(\{.*\})", l)
    if not m:
        continue
    d = json.loads(m.group(1))
    if "kill_n" in d:
        if d.get("spawn_id"):
            where[str(d["spawn_id"])] = pull
    elif d.get("result") in ("pulling", "cleared", "gave_up"):
        pull += 1
print("pulls %d, spawns killed %d" % (pull, len(where)))
together = split = unseen = 0
for pid, members, text in packs:
    got = {x: where[x] for x in members if x in where}
    if len(got) < 2:
        unseen += 1
        continue
    ok = len(set(got.values())) == 1
    together += ok
    split += not ok
    print("%s\t%s\tkilled %d/%d\t%s" % ("together" if ok else "SPLIT", pid, len(got), len(members),
                                        " ".join("%s@%d" % (x, p) for x, p in got.items())))
print("retail packs: %d together, %d split, %d not reached" % (together, split, unseen))
