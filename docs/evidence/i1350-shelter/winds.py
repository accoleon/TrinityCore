#!/usr/bin/env python3
"""Per-instance Harsh Winds account from a Den of Nalorakk Server.log.

Exposure = sum over members of the time between `gains Harsh Winds 1252825` and the matching `loses`.
Eligible = sum over wind windows of the alive members in Enduring Winter (the script's own `Harsh Winds end`
account line, which adds the tick time of each alive player in the area while the wind blows).
Wind 1 (the instance's first wind) is reported per member against the 10 s bound; winds 2 and later are pooled
against the 10% bound, each exposed member listed.
Usage: winds.py Server.log
"""
import re
import sys
from collections import defaultdict

TS = r"\[(\d+)\]"
begin_re = re.compile(TS + r" Harsh Winds begin \(instance (\d+), cycle (\d+)\)")
end_re = re.compile(TS + r" Harsh Winds end \(instance (\d+), cycle (\d+)\): exposed (\d+) ms of (\d+) ms eligible \((.*)\)")
aura_re = re.compile(TS + r" (\S+) (gains|loses) Harsh Winds 1252825 \(instance (\d+), at ([-\d.]+), ([-\d.]+)\)")
start_re = re.compile(TS + r" Harsh Winds cycle start .*instance (\d+), cycle (\d+)\)")
dead_re = re.compile(TS + r" Harsh Winds ended for good \(The Winter Squall died, instance (\d+)\)")

winds = defaultdict(list)       # instance -> [(cycle, begin_ms, end_ms, exposed, eligible, members)]
begins = {}
open_gain = {}                  # (instance, name) -> (ms, x, y)
exposure = defaultdict(lambda: defaultdict(int))  # instance -> name -> ms
gains = defaultdict(list)
starts = defaultdict(list)
dead = {}

for line in open(sys.argv[1], errors="replace"):
    if "Den of Nalorakk" not in line:
        continue
    if m := begin_re.search(line):
        begins[(m[2], m[3])] = int(m[1])
    elif m := end_re.search(line):
        winds[m[2]].append((int(m[3]), begins.get((m[2], m[3])), int(m[1]), int(m[4]), int(m[5]), m[6]))
    elif m := aura_re.search(line):
        ms, name, what, inst = int(m[1]), m[2], m[3], m[4]
        if what == "gains":
            open_gain[(inst, name)] = (ms, m[5], m[6])
            gains[inst].append((ms, name, m[5], m[6]))
        elif (inst, name) in open_gain:
            exposure[inst][name] += ms - open_gain.pop((inst, name))[0]
    elif m := start_re.search(line):
        starts[m[2]].append((int(m[1]), int(m[3])))
    elif m := dead_re.search(line):
        dead[m[2]] = int(m[1])

member_re = re.compile(r"(\S+) (\d+)/(\d+)")
WIND1_MAX_MS = 10000

for inst in sorted(set(winds) | set(starts) | set(dead)):
    ws = winds[inst]
    print(f"instance {inst}: cycle starts {starts[inst]}, winds {len(ws)}, Squall dead at {dead.get(inst)}")
    if ws:
        cycle, b, e, x, el, members = ws[0]
        per = [(n, int(a)) for n, a, _ in member_re.findall(members)]
        worst = max((a for _, a in per), default=0)
        print(f"  wind 1 (cycle {cycle}) [{b}..{e}]: per member {', '.join(f'{n} {a} ms' for n, a in per)};"
              f" worst {worst} ms {'PASS' if worst <= WIND1_MAX_MS else 'FAIL'}")
    later = ws[1:]
    eligible = sum(w[4] for w in later)
    exposed = sum(w[3] for w in later)
    pct = 100.0 * exposed / eligible if eligible else 0.0
    print(f"  winds 2+ ({len(later)}): exposed {exposed} ms of {eligible} ms eligible -> {pct:.1f}%"
          f" {'PASS' if eligible and pct <= 10.0 else 'FAIL'}; Squall {'dead' if inst in dead else 'alive'}"
          f" -> party {'PASS' if inst in dead and ws and worst <= WIND1_MAX_MS and eligible and pct <= 10.0 else 'FAIL'}")
    for cycle, b, e, x, el, members in ws:
        out = [f"{n} {a}" for n, a, _ in member_re.findall(members) if int(a) > 0]
        print(f"  wind cycle {cycle} [{b}..{e}]: exposed {x} / eligible {el} ms; exposed members: {', '.join(out) or '-'}")
    for ms, name, x, y in gains[inst]:
        print(f"  gains {ms} {name} at ({x}, {y})")
