"""t4.py WORKDIR: when the first Spirit of Hunger stands within 8 yd of the tank, and from then for 30 s which share of each dealer's
single-target abilities goes into it, and into what the rest goes."""
import sys, math
from common import *
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
AB = R["abil"]
from names import N as DB2
nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
ST = {"Feral": ["melee", "Ferocious Bite", "Rake", "Ravage", "Shred", "Rip"], "Arms": ["melee", "Mortal Strike", "Execute", "Overpower", "Slayer's Strike", "Heroic Strike", "Slam"],
      "Outlaw": ["melee", "Between the Eyes", "Dispatch", "Sinister Strike", "Main Gauche", "Killing Spree", "Pistol Shot"], "tank": ["melee", "Tiger Palm", "Blackout Kick", "Touch of Death"]}
EN = {SPIRIT: "Spirit", EFFIGY: "Effigy", STRIKER: "Striker", GATHERER: "Gatherer", TENDER: "Tender", MATRIARCH: "Matriarch", YEARLING: "Yearling"}
def share(P, lo, hi):
    for m, ab in ST.items():
        rows = [x for x in P["done"] if x[1] == m and lo <= x[0] < hi]; tot = sum(x[3] for x in rows); sp = sum(x[3] for x in rows if x[4] == SPIRIT); s = []
        for a in ab:
            v = [x for x in rows if nm(x[2]) == a]; t = sum(x[3] for x in v)
            if t: s.append(f"{a} {t/1e6:.1f}M {100*sum(x[3] for x in v if x[4] == SPIRIT)/t:.0f}%")
        o = C.Counter()
        for x in rows:
            if nm(x[2]) in ab: o[EN.get(x[4], x[4])] += x[3]
        st = sum(o.values()) or 1
        print(f"    {m:6} all {tot/1e6:5.1f}M, Spirit {sp/1e6:4.1f}M; " + ", ".join(s) + " | into " + " ".join(f"{k} {100*v/st:.0f}%" for k, v in o.most_common(4)))
def main():
    print("ref: Spirit in the stack from about -3"); share(R, -3, 27)
    for k, P in O.items():
        tr = []
        for s, d, U in P["pack"]:
            for u in U:
                if u[0] == str(SPIRIT): tr.append((s, math.dist((float(u[1]), float(u[2])), (d["tank_x"], d["tank_y"])), int(u[3])))
        near = next((t for t, y, h in tr if y <= 8 and t > -8), None)
        firsts = {m: next((round(x[0], 1) for x in P["done"] if x[1] == m and x[4] == SPIRIT), None) for m in ORDER}
        print(f"{k}: Spirit first in the fight rows {tr[0][0] if tr else None}, within 8 yd {near}; yards at -5..40: " + " ".join(f"{T}:" + next((f"{y:.0f}/{h}%" for t, y, h in tr if abs(t - T) < .5), "-") for T in (-5, 0, 5, 10, 15, 20, 25, 30, 40)) + f"; first hit by {firsts}")
        first = {m: next((round(x[0], 1) for x in P["done"] if x[1] == m and x[0] > -12 and x[3] > 0), None) for m in ORDER}
        print("    first damage after -12:", first)
        if near is not None: share(P, near, min(near + 30, 90))
    first = {m: next((round(x[0], 1) for x in R["done"] if x[1] == m and x[0] > -12 and x[3] > 0), None) for m in ORDER}; print("ref first damage", first)
    print("party damage in 2.5 s steps from -5 by dealer: ref / ours median")
    for m in ORDER: print(f"  {m:6} " + " ".join(f"{sum(x[3] for x in R['done'] if x[1]==m and a<=x[0]<a+2.5)/1e6:.1f}/{med([sum(x[3] for x in P['done'] if x[1]==m and a<=x[0]<a+2.5) for P in O.values()])/1e6:.1f}" for a in [i * 2.5 for i in range(-2, 12)]))
if __name__ == "__main__": main()
