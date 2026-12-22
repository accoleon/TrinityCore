"""t6.py WORKDIR: damage on the first Spirit in the 30 s from its arrival by member and ability: M, hits, M a hit; reference / ours mean; cooldown and burst casts' times."""
import sys
from common import *
from t4 import EN, nm
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
near = {"ua": 20.4, "ub": 10.2, "uc": 14.5, "ud": -2.4, "ue": 6.7, "uf": .7}
def sp(P, lo): 
    c = C.defaultdict(lambda: [0, 0])
    for x in P["done"]:
        if x[4] == SPIRIT and lo <= x[0] < lo + 30: v = c[(x[1], nm(x[2]))]; v[0] += x[3]; v[1] += 1
    return c
a = sp(R, -3); os_ = {k: sp(P, near[k]) for k, P in O.items()}
ks = set(a) | {k for o in os_.values() for k in o}; z = [0, 0]
rows = [(k, a.get(k, z), [sum(o.get(k, z)[i] for o in os_.values()) / 6 for i in (0, 1)]) for k in ks]
print("sum", sum(r[1][0] for r in rows) / 1e6, sum(r[2][0] for r in rows) / 1e6)
for k, x, y in sorted(rows, key=lambda r: -(r[1][0] - r[2][0]))[:34]: print(f"  {k[0]:6} {k[1]:26} {x[0]/1e6:5.2f} [{x[1]:3}] {x[0]/1e3/max(1,x[1]):5.0f}k / {y[0]/1e6:5.2f} [{y[1]:5.1f}] {y[0]/1e3/max(1,y[1]):5.0f}k")
print(" ours more:", [(k, round((y[0] - x[0]) / 1e6, 2)) for k, x, y in sorted(rows, key=lambda r: (r[1][0] - r[2][0]))[:8]])
BUR = {"Feral": ["Berserk", "Incarnation: Avatar of Ashamane", "Frantic Frenzy", "Feral Frenzy", "Convoke the Spirits", "Tiger's Fury", "Primal Wrath", "Ferocious Bite", "Ravage"], "Arms": ["Avatar", "Colossus Smash", "Bladestorm", "Ravager", "Sweeping Strikes", "Cleave", "Mortal Strike", "Execute", "Demolish"], "Outlaw": ["Adrenaline Rush", "Blade Flurry", "Killing Spree", "Blade Rush", "Between the Eyes", "Roll the Bones", "Keep It Rolling", "Dispatch"], "tank": ["Exploding Keg", "Invoke Niuzao, the Black Ox", "Touch of Death", "Celestial Brew", "Celestial Infusion", "Purifying Brew", "Chi Burst", "Keg Smash", "Tiger Palm", "Blackout Kick"]}
for m, l in BUR.items():
    for n in l:
        v = [[round(x[0]) for x in P["casts"] if x[1] == m and nm(x[2]) == n and -12 <= x[0] < 45] for P in [R] + list(O.values())]
        if any(v): print(f"  {m:6} {n:22} ref {v[0]} | " + " | ".join(str(q) for q in v[1:]))
for m in ORDER:
    c = C.Counter(nm(x[2]) for x in R["casts"] if x[1] == m and -5 <= x[0] < 30); o = C.Counter(nm(x[2]) for P in O.values() for x in P["casts"] if x[1] == m and -5 <= x[0] < 30)
    print(m, "casts -5..30 ref/ours:", ", ".join(f"{k} {c[k]}/{o[k]/6:.1f}" for k in sorted(set(c) | set(o), key=lambda k: -max(c[k], o[k] / 6))[:24]))
