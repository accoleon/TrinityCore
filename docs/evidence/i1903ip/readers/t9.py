"""t9.py WORKDIR: the tank from -25 to +15: damage, health, heals and defensives by 2.5 s, the reference beside the parties."""
import sys
from common import *
from t4 import nm
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
B = [i * 2.5 for i in range(-10, 7)]
print("from       " + " ".join(f"{b:5.1f}" for b in B))
for k, P in [("ref", R)] + list(O.items()):
    T = [x for x in P["taken"] if x[1] == "tank"]; H = [x for x in P["heal"] if x[1] == "tank"]
    f = lambda rows, v: " ".join(f"{sum(v(x) for x in rows if b <= x[0] < b + 2.5)/1e6:5.2f}" for b in B)
    print(k, "removed  ", f(T, lambda x: x[3])); print(k, "incoming ", f([x for x in T if x[6]], lambda x: x[3] + x[4])); print(k, "healed   ", f(H, lambda x: x[3]))
    if k != "ref": print(k, "hp %     ", " ".join(f"{next((100*x[11]/x[8] for x in T if b <= x[0] < b + 2.5 and x[8]), 0):5.0f}" for b in B))
    print("   swings " + " ".join(f"{sum(1 for x in T if b <= x[0] < b + 2.5 and nm(x[2]) == 'melee'):5}" for b in B))
    print("   casts  " + ", ".join(f"{x[0]:.0f} {nm(x[2])}" for x in P["casts"] if x[1] == "tank" and -25 <= x[0] < 6))
    by = C.Counter()
    for x in H:
        if -25 <= x[0] < 0: by[(x[2], nm(x[5]))] += x[3]
    print("   heals before 0: " + ", ".join(f"{a[0]} {a[1]} {v/1e6:.2f}" for a, v in by.most_common(8)))
    by = C.Counter()
    for x in T:
        if -25 <= x[0] < 0: by[(x[5], nm(x[2]))] += x[3]
    print("   removed before 0: " + ", ".join(f"{a[0]} {a[1]} {v/1e6:.2f}" for a, v in by.most_common(8)))
