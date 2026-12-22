"""reach.py: which living creatures the party's area spells miss. For seconds with LO+ creatures alive: share of living creatures the party
(and the melee area spells) hit within 1.5 s, per entry; ours also from Group.pull.stand_pack (near = within reach of the tank, far list with its state).
Usage: reach.py [LO]"""
import json, sqlite3, sys, re
from collections import defaultdict, Counter
import pack_lib as L
SP = L.mpc.Spells()
LO = int(sys.argv[1]) if len(sys.argv) > 1 else 7
MELEE = {"Druid-Feral": {"Swipe", "Primal Wrath", "Unseen Swipe", "Ravage"}, "Warrior-Arms": {"Cleave", "Bladestorm", "Reap the Storm", "Dreadnaught"},
         "Rogue-Outlaw": {"Blade Flurry"}, "Monk-Brewmaster": {"Keg Smash", "Breath of Fire", "Spinning Crane Kick"}}


def run(sides):
    tot = defaultdict(lambda: [0, 0, 0]); hist = defaultdict(lambda: [0, 0])
    for s in sides:
        n = L.alive_at(s); anyh = defaultdict(set); mel = defaultdict(set)
        for spec, rows in s.dmg.items():
            ids = MELEE.get(spec, ())
            for t, sp, amt, tgt, *_ in rows:
                for k in (int(t - 1.5), int(t), int(t + 1.5)):
                    anyh[k].add(tgt)
                    if sp and SP.name(sp) in ids:
                        mel[k].add(tgt)
        for tgt, (a, b, d, e) in s.life.items():
            for k in range(int(a), int(b) + 1):
                if n[k] >= LO:
                    r = tot[e]; r[0] += 1; r[1] += tgt in anyh[k]; r[2] += tgt in mel[k]
    return tot


if __name__ == "__main__":
    al = [s for k in L.ARCH for s in L.ours(k)]
    names = {}
    con = sqlite3.connect(f"file:{al[0].path}?mode=ro&immutable=1", uri=True)
    r, o = [run([L.ref(x)]) for x in ("26582959", "27681167", "27596246", "27700909")], run(al)
    print(f"seconds with {LO}+ alive: share of the living creatures hit within 1.5 s by the party / by a melee area spell; creature-seconds")
    for lab, q in [("26582959", r[0]), ("27681167", r[1]), ("27596246", r[2]), ("27700909", r[3]), ("ours", o)]:
        c = [sum(v[i] for v in q.values()) for i in range(3)]
        print(f"  {lab:10s} {c[1] / c[0]:.2f} / {c[2] / c[0]:.2f}  {c[0]}")
    print("by entry: ref 26582959 | ours")
    for e in sorted(o, key=lambda e: -o[e][0])[:16]:
        nm = con.execute("select json_extract(payload,'$.target') from event where feature='damage' and type='done' and json_extract(payload,'$.target_entry')=? limit 1", (e,)).fetchone()
        x = r[0].get(e, [0, 0, 0]); y = o[e]
        print(f"  {e} {str(nm and nm[0])[:26]:26s} {x[1] / max(x[0], 1):.2f} / {x[2] / max(x[0], 1):.2f} {x[0]:5d} | {y[1] / y[0]:.2f} / {y[2] / y[0]:.2f} {y[0]:6d}")
    print("ours, stand_pack rows (tank standing), by creatures fighting: near share, spread yd, rows; far creatures by entry:state")
    b = defaultdict(list); far = Counter(); farn = 0; seen = 0
    for path, run_ in sorted({(s.path, s.run) for s in al}):
        c = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True)
        for (p,) in c.execute("select payload from event where run_id=? and feature='pull' and type='stand_pack'", (run_,)):
            d = json.loads(p)
            if not d.get("stand") or d.get("tank_moving"):
                continue
            f = d["fighting"]; b[min(f, 20)].append((d["near"] / max(f, 1), d["spread_yd"], d["s"]))
            if f >= LO:
                seen += f
                for it in (d.get("far") or "").split(";"):
                    q = it.split(":")
                    if len(q) > 5:
                        far[(q[0], q[3] if q[3] in ("tank", "none") else "member", q[4], q[6] if len(q) > 6 else "")] += 1; farn += 1
    for f in sorted(b):
        v = b[f]; print(f"  {f:3d}: near {sum(x[0] for x in v) / len(v):.2f} spread {sum(x[1] for x in v) / len(v):4.1f}  rows {len(v)}")
    print(f"  far {farn} of {seen} creature-rows at {LO}+:")
    for k, v in far.most_common(14):
        print("   ", k, v)
