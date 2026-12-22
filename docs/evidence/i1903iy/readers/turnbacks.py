"""turnbacks.py DB RUN: per Sentinel of Winter pull, how often the arena guard turned a damage dealer back in 92 to 114 s (the second Shivercore pair)."""
import sys
from collections import Counter
from ours import load, role
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter"):
    c = Counter(role(p, e[1]) for e in p["ev"] if e[2] == "Combat.encounter" and e[3] == "arena_walk_in" and 92 <= e[0] <= 114)
    print(p["tag"], p["result"], f"{p['len']:.0f} s", sum(c[r] for r in ("Feral", "Arms", "Outlaw")), dict(c))
