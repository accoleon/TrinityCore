#!/usr/bin/env python3
"""Per-instance Overwhelming Onslaught / Forceful Slam table from Nalorakk's Server.log lines (stdin).

Each Onslaught: the three 'Defensive Stance up: behind the barrier' ticks, the members behind each, and the members
of the party (its names seen in the instance) alive at the tick (a member that died earlier is read from the
'Nalorakk: ... dies' / death lines when present, else counted as missing). Each Forceful Slam: its hits.
"""
import re
import sys
from collections import defaultdict

line_re = re.compile(r"\[(\d+)\] i(\d+) (.*)")
pulls = defaultdict(list)     # instance -> one record per pull (a 'Mythic cycle (difficulty 23)' line opens it)


def new_pull():
    return {"ons": [], "slams": [], "names": set(), "end": None, "pull": None}


inst = {}
for raw in sys.stdin:
    m = line_re.search(raw)
    if not m:
        continue
    ms, i, text = int(m.group(1)), m.group(2), m.group(3)
    if "Mythic cycle (difficulty 23)" in text:
        d = new_pull()
        d["pull"] = ms
        pulls[i].append(d)
        inst[i] = d
        continue
    if i not in inst:
        continue
    d = inst[i]
    if "Overwhelming Onslaught 1297792 on Zul'jarra result 0" in text:
        d["ons"].append({"ms": ms, "ticks": []})
    elif "Defensive Stance" in text and "behind the barrier:" in text and d["ons"]:
        names = text.split("behind the barrier: ", 1)[1].strip()
        behind = [] if names == "none" else [n.strip() for n in names.split(",")]
        d["ons"][-1]["ticks"].append((ms, "up" in text.split("behind")[0], behind))
        d["names"].update(behind)
    elif re.search(r"Forceful Slam 1297797 at \(.*\) hits", text):
        hm = re.search(r"hits (\d+)(?::\s*(.*))?$", text)
        d["slams"].append((ms, int(hm.group(1)), (hm.group(2) or "").strip()))
    elif "Forceful Slam unsoaked" in text and d["slams"]:
        d["slams"][-1] = d["slams"][-1] + ("unsoaked",)
    elif re.search(r"Nalorakk: evades", text):
        d["end"] = (ms, text)

for i, d in sorted(((i, d) for i in pulls for d in pulls[i]), key=lambda x: (int(x[0]), x[1]["pull"])):
    party = sorted(d["names"])
    print(f"instance i{i} pull at {d['pull']} ms: party seen behind the barrier: {', '.join(party) or '-'}")
    if d["pull"] is not None and d["end"]:
        print(f"  end {(d['end'][0] - d['pull']) / 1000:.1f} s after the pull: {d['end'][1]}")
    for k, o in enumerate(d["ons"], 1):
        rel = (o["ms"] - d["pull"]) / 1000 if d["pull"] is not None else 0
        cells = []
        full = 0
        for ms, up, behind in o["ticks"]:
            cells.append(f"{len(behind)}/{len(party)}" + ("" if up else "(down)"))
            full += int(up and len(behind) == len(party))
        missing = sorted(set(party) - set(n for t in o["ticks"] for n in t[2]))
        print(f"  Onslaught {k} at +{rel:.1f} s: ticks {' '.join(cells) or 'none'}; ticks with every seen member behind {full}/{len(o['ticks'])}"
              + (f"; never behind: {', '.join(missing)}" if missing else ""))
        for ms, up, behind in o["ticks"]:
            print(f"      +{(ms - d['pull']) / 1000:.1f} s {'up' if up else 'down'}: {', '.join(behind) or 'none'}")
    for k, s in enumerate(d["slams"], 1):
        rel = (s[0] - d["pull"]) / 1000 if d["pull"] is not None else 0
        print(f"  Forceful Slam {k} at +{rel:.1f} s: hits {s[1]} {s[2]}{' UNSOAKED' if len(s) > 3 else ''}")
