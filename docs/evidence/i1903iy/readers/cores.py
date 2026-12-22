"""Fractured Shivercores of each pull: seen, dead, Winter's Shrouds cast to the end (hits at one instant), stopped, damage by role, members alive. Ours, then the references.
usage: cores.py REF_POS_DIR DB RUN [DB RUN ...]"""
import sys, glob, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
def key(d): return d.get("target_guid") if isinstance(d.get("target_guid"), str) else None
for db, run in zip(sys.argv[2::2], sys.argv[3::2]):
    for p in load(db, int(run), "Sentinel of Winter", ("Combat.damage", "Group.pull", "Combat.rotation", "Combat.death")):
        print(f"== {p['tag']} {p['result']} {p['len']:.0f} s; deaths", [(round(t), role(p, g), s) for g, t, s, k in p["deaths"]])
        K = {}
        for t, g, k, ty, x, y, d in p["ev"]:
            if k == "Combat.damage" and ty in ("done", "white") and d.get("target_entry") == 244759 and key(d):
                q = K.setdefault(key(d).split("-")[-1], dict(first=t, dead=None, by=C.Counter(), roles=C.Counter(), sh=[], stop=[]))
                q["last"] = t
                if ty == "done": q["roles"][role(p, g)] += d.get("amount") or 0
                if d.get("killed"): q["dead"] = t
            if k == "Combat.damage" and ty == "taken" and d.get("spell") == 1235829:
                q = K.setdefault((d.get("source_guid") or "?").split("-")[-1], dict(first=t, dead=None, by=C.Counter(), roles=C.Counter(), sh=[], stop=[]))
                if not q["sh"] or t - q["sh"][-1] > 1: q["sh"].append(round(t))
        ends = [round(t) for t, g, k, ty, x, y, d in p["ev"] if ty == "interrupt_outcome" and d.get("spell") == 1235829 and d.get("result") == "interrupted"]
        seen = [round(t) for t, g, k, ty, x, y, d in p["ev"] if k == "Group.pull" and ty == "add" and d.get("entry") == 244759]
        for i, q in sorted(K.items(), key=lambda z: z[1]["first"]):
            tot = sum(q["roles"].values()) or 1
            print(f"   core {i}: first {q['first']:.0f} dead {q['dead'] and round(q['dead'])}, shrouds through {q['sh']}, damage {tot/1e6:.1f}M", {r: round(100 * v / tot) for r, v in q["roles"].most_common()})
        print("   stops at", ends)
print("\nreferences: core life from its first Shroud's begin (2.0 s after it appears) to its death; casts through; stops")
for f in sorted(glob.glob(sys.argv[1] + "/pos_*.json")):
    r = Run(f); out = []
    for k in sorted((k for k in r.pos if k[0] in r.core), key=lambda k: r.pos[k][0]):
        def of(e, w): return (e.get(w + "ID"), e.get(w + "Instance", 0)) == k
        b = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235829 and e["dt"] == "CastsE" and e["type"] == "begincast" and of(e, "source")]
        c = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1235829 and e["dt"] == "CastsE" and e["type"] == "cast" and of(e, "source")]
        s = [r.t(e) for e in r.ev if e["dt"] == "InterruptsF" and e.get("extraAbilityGameID") == 1235829 and of(e, "target")]
        d = [r.t(e) for e in r.ev if e.get("abilityGameID") == 1234314 and e["type"] == "cast" and e["dt"] == "CastsE" and of(e, "source")]
        if b: out.append("%.0f: %s, %d of %d through, %d stops, maxhp %.1fM" % (b[0] - 2, "lived %.0f" % (d[0] - b[0] + 2) if d else "alive at the end", len(c), len(b), len(s), r.pos[k][0][4] / 1e6))
    print("+%d" % r.lvl, "; ".join(out))
