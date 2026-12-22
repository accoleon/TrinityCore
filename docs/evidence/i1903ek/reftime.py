#!/usr/bin/env python3
"""Per 10 s of a boss pull of the reference: damage per player, on the boss and on others (k/s), and the number of targets hit."""
import sys, collections
sys.argv = [sys.argv[0]] + sys.argv[1:]
import boss
boss.SP = None
ref, T, pl, ab = boss.load_ref(sys.argv[1], sys.argv[2])
nm = {"hoard": "The Hoardmonger", "sentinel": "Sentinel of Winter", "nalorakk": "Nalorakk"}[sys.argv[2]]
print("t    " + "  ".join(f"{s.split('-')[1][:9]:>15s}" for s in pl) + "   party  (boss + other k/s)")
for b in range(0, int(T) + 1, 10):
    r, tot = [], 0
    for s, x in pl.items():
        a = sum(d[2] for d in x["dmg"] if b <= d[0] < b + 10 and d[5] == nm) / 1e4
        o = sum(d[2] for d in x["dmg"] if b <= d[0] < b + 10 and d[5] != nm) / 1e4
        tot += a + o; r.append(f"{a:7.0f}+{o:7.0f}")
    print(f"{b:4d} " + "  ".join(r) + f" {tot:7.0f}")
h = collections.defaultdict(lambda: [1e9, 0, 0])
for x in pl.values():
    for d in x["dmg"]:
        v = h[d[5]]; v[0] = min(v[0], d[0]); v[1] = max(v[1], d[0]); v[2] += d[2]
for k, v in sorted(h.items(), key=lambda q: -q[1][2]): print(f"{k:28s} {v[0]:6.1f}-{v[1]:6.1f} s  {v[2]/1e6:7.1f}M")
