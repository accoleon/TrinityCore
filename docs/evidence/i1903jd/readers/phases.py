"""Damage per second in thousands to the Sentinel of Winter and its Shivercores (trash left out), per cycle and part, per member; alive seconds counted.
usage: phases.py REF_POS_JSON DB RUN ID,ID..."""
import sys, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from damage import ref, ours, part
from ours import load
MINE = ("Sentinel of Winter", "Fractured Shivercore")
PARTS = ("open", "cores", "after", "storm"); ROLES = ("Arms", "Outlaw", "Feral", "Brew", "Resto")
def table(name, l, dmg, cores, cast):
    sec = C.Counter(); d = C.defaultdict(C.Counter); tr = C.Counter()
    for i in range(int(l * 10)): sec[(int(i / 10 // 63.1), part(i / 10, cores))] += .1
    for t, w, tgt, a, s in dmg:
        k = (int(max(t, 0) // 63.1), part(t, cores))
        if tgt in MINE: d[k][w] += a
        else: tr[k] += a
    print(f"== {name} {l:.0f} s")
    for k in sorted(sec, key=lambda k: (k[0], PARTS.index(k[1]))):
        if sec[k] < 2: continue
        print(f"   cycle {k[0]+1} {k[1]:5s} {sec[k]:4.0f} s  party {sum(d[k].values())/1e3/sec[k]:5.0f} | " + " ".join(f"{w} {d[k][w]/1e3/sec[k]:4.0f}" for w in ROLES) + (f" | others {tr[k]/1e3/sec[k]:.0f}" if tr[k] > 1e6 else ""))
table("reference", *ref(sys.argv[1]))
for p in load(sys.argv[2], int(sys.argv[3]), "Sentinel of Winter", ("Combat.damage", "Combat.rotation"), [int(x) for x in sys.argv[4].split(",")]): table(f"{p['tag']} {p['id']} {p['result']}", *ours(p))
