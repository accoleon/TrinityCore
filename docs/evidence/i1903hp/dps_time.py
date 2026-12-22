"""dps_time.py DB RUNS: damage on the boss a second in 20 s steps of the fight, per spec, ours (parties that still have five members) / reference; then the
seconds of each side's cooldowns, potions, trinkets and Bloodlust, and the reference's reflected hits."""
import collections, json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); sp = mpc.Spells(); ST = 20; n = int(RL // ST) + 1
D = {}; C = collections.defaultdict(lambda: collections.defaultdict(list))
for k, t, m, o, run in pulls:
    for g, s in m.items():
        d, ca = events(c, run, g, o, o + min(t, RL) * 1e3); D[k, s] = (d, ca, min(t, RL))
for s in SPEC.values():
    line = []
    for i in range(n):
        a = [sum(e[2] for e in D[k, s][0] if i * ST <= e[0] < (i + 1) * ST) / ST for k, t, *_ in pulls if t >= (i + 1) * ST]; b = sum(e[2] for e in R[s][0] if i * ST <= e[0] < (i + 1) * ST) / min(ST, RL - i * ST)
        line.append(f"{(sum(a) / len(a) if a else 0) / 1e3:.0f}/{b / 1e3:.0f}")
    print(f"{s:12}", " ".join(f"{x:>8}" for x in line))
W = {"Arms": ["Avatar", "Colossus Smash", "Bladestorm", "Spell Reflection"], "Outlaw": ["Adrenaline Rush", "Killing Spree", "Roll the Bones", "Keep It Rolling", "Blade Rush"], "Feral": ["Incarnation: Avatar of Ashamane", "Tiger's Fury", "Frantic Frenzy", "Convoke the Spirits", "Bear Form"], "Brewmaster": ["Invoke Niuzao, the Black Ox"], "Restoration": []}
known = {n for v in W.values() for n in v}
for s in SPEC.values():
    print("\n" + s)
    for x in W[s]:
        ro = " ".join(f"{t:.0f}" for t, i in R[s][1] if sp.name(i) == x); print(f"  {x}: reference {ro}"); print("     ", " | ".join(f"{k} " + " ".join(f"{t:.0f}" for t, i in D[k, s][1] if sp.name(i) == x) for k, *_ in pulls[8:]))
    print("  reference's casts of few uses:", {sp.name(i): [round(t) for t, j in R[s][1] if j == i] for i, q in collections.Counter(i for _, i in R[s][1]).items() if q <= 3})
print("\nreflected:", [(round(e[0], 1), e[1], sp.name(e[1]), e[2]) for e in R["Arms"][0] if "Reflect" in sp.name(e[1])])
