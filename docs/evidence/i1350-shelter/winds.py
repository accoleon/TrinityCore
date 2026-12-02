#!/usr/bin/env python3
"""Per-instance Harsh Winds account from a Den of Nalorakk Server.log.

Exposure = sum over members of the time between `gains Harsh Winds 1252825` and the matching `loses`.
Eligible = sum over wind windows of the alive members in Enduring Winter (the script's own `Harsh Winds end`
account line, which adds the tick time of each alive player in the area while the wind blows).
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

for inst in sorted(set(winds) | set(starts) | set(dead)):
    eligible = sum(w[4] for w in winds[inst])
    exposed_acc = sum(w[3] for w in winds[inst])
    exposed_pairs = sum(exposure[inst].values())
    pct = 100.0 * exposed_pairs / eligible if eligible else 0.0
    print(f"instance {inst}: cycle starts {starts[inst]}, winds {len(winds[inst])}, Squall dead at {dead.get(inst)}")
    print(f"  exposure (gains..loses) {exposed_pairs} ms, script account {exposed_acc} ms, eligible {eligible} ms -> {pct:.1f}%"
          f" {'PASS' if inst in dead and pct <= 10.0 else 'FAIL'}")
    for cycle, b, e, x, el, members in winds[inst]:
        print(f"  wind cycle {cycle} [{b}..{e}]: exposed {x} / eligible {el} ms ({members})")
    for ms, name, x, y in gains[inst]:
        print(f"  gains {ms} {name} at ({x}, {y})")
