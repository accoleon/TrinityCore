"""lanes.py PICKLES REF.json: every second of a +20 key outside the three bosses, by what the party did.
fight = damage goes between party and creatures and no gather walks; draw = the same while the tank gathers (its chain opened, not at its stand);
walk = the tank moves over 2 yd/s; recover = a member is dead or the first 60 s after; the seconds the tank stands (wait) go to the lane of its last row up to 8 s before."""
import sys, json, collections as C
import mj, ref, keys
LANE = [("regroup", "a member behind"), ("patrol", "a patrol"), ("consumable", "drinking, food, flask"), ("passage", "a passage"), ("shelter", "a shelter"), ("gate", "the gate's object"), ("boon", "a boon"),
        ("prepull", "a boss countdown"), ("recovery", "recovery"), ("forces", "forces"), ("capacity", "the pull is planned"), ("walk_plan", "the pull is planned"), ("cross", "a link")]
def lane(f, y, d):
    n = f + "." + y + " " + str(d.get("kind", "")) + " " + str(d.get("step", ""))
    if y == "regroup" and d.get("result") not in ("holding", "gave_up", "strung_out"): return None
    for k, v in LANE:
        if k in n: return v
def main():
    RF = json.load(open(sys.argv[2])); tot = {}
    for P in mj.load(sys.argv[1]):
        if P["lv"] != 20: continue
        o = keys.build(P); m = keys.marks(o["kill"], o["end"]); cl = list(o["cls"]); tank = next(g for g, x in P["mem"].items() if mj.role(x) == "tank")
        draws = []; op = None; rows = []
        for s, g, f, y, d, x, z in P["ev"]:
            if f == "pull" and y == "chain":
                if d.get("result") in ("start", "target") and op is None: op = s
                elif d.get("result") in ("gathered", "stand", "collapse", "ended", "end") and op is not None: draws.append((op, s)); op = None
            if g == tank or f in ("lead", "pull", "controller"):
                l = lane(f, y, d)
                if l: rows.append((s, l))
        k = C.Counter(); j = 0; last = None; st = [C.Counter() for _ in range(3)]
        for i, c in enumerate(cl):
            while j < len(rows) and rows[j][0] < i + 1: last = rows[j]; j += 1
            if c == "fight" and any(a <= i <= b and b - a < 60 for a, b in draws): c = "draw"
            if c == "wait": c = "wait: " + (last[1] if last and i - last[0] <= 8 else "no row")
            for q, n in ((0, 0), (1, 2), (2, 4)):
                a, b = m[n], m[n + 1]
                if a is not None and a <= i < (b if b is not None else len(cl)): st[q][c] += 1
        tot[P["s"]] = st
    names = sorted({c for v in tot.values() for q in v for c in q}, key=lambda c: (c.startswith("wait"), c))
    for q, t in enumerate(["to The Hoardmonger (reference 238 = 206 fight and draw, 0 walk, 32 wait)", "to Sentinel of Winter (reference 485 = 462, 3, 20)", "to Nalorakk (reference 346 = 292, 9, 46)", "all three (reference 1069 = 960, 12, 98)"]):
        print("\n" + t + "\nwhat | " + " | ".join(tot))
        for n in names + ["sum"]:
            v = [sum((st[q] if q < 3 else st[0] + st[1] + st[2]).values()) if n == "sum" else (st[q] if q < 3 else st[0] + st[1] + st[2])[n] for st in tot.values()]
            if any(v): print(n, "|", " | ".join(map(str, v)))
main()
