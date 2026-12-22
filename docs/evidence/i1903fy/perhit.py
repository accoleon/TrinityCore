"""perhit.py [archive.sqlite]: non-critical damage a hit in units of attack power (attack power at the last cast or swing), outside the majors (Feral: Tiger's Fury, Incarnation, Berserk; Outlaw: Adrenaline Rush), by spell id:
the references with 6 to 10 creatures alive against our bots at 8 training dummies (this build). Lower quarter, median, upper quarter. A dungeon's armor, debuffs and party buffs differ from the dummies', so a row
stands out against the other rows of its spec; "of spec" is the row's ratio over the median ratio of the spec's direct hits (or of its periodic ones)."""
import bisect, sqlite3
from split import *
DB = next((a for a in sys.argv[1:] if a.endswith(".sqlite")), "/tmp/fy/dummies.sqlite"); BOT = {"Feral": "Tuflashor", "Outlaw": "Saedragliax"}
MAJ = {"Feral": (5217, 102543, 106951), "Outlaw": (13750,)}
def our_hits(spec, majors=False):
    c = sqlite3.connect(f"file:{DB}?mode=ro", uri=True); g = c.execute("select guid from bot where name=?", (BOT[spec],)).fetchone()[0]; out = defaultdict(list); ap = 0; up = set()
    for t, f, ty, p in c.execute("select t,feature,type,payload from event where guid=? and ((feature='damage' and type in ('done','white')) or (feature='metrics' and type='aura')) order by id", (g,)):
        d = json.loads(p)
        if f == "metrics":
            if d["spell"] in MAJ[spec]: (up.add if d["what"] != "remove" else up.discard)(d["spell"])
        elif ty == "white": ap = d["ap"] if d.get("hand") == "main" and d["ap"] else ap
        elif d["target_entry"] == 225982 and ap and not d["crit"] and d["amount"] and bool(up) == majors: out[d["spell"]].append((d["amount"] / ap, d.get("kind")))
    return out
def ref_hits(spec, majors=False, lo=6, hi=10):
    out = defaultdict(list)
    for q in ref_runs(spec):
        if spec == "Feral" and "Frantic Frenzy" and not any(x[1] in (441591,) for x in q.dmg): continue
        ct = [(c[0], c[3]) for c in q.casts if c[3]]; ts = [c[0] for c in ct]
        for s in stands(q):
            for x in s.dmg:
                if x[4] or not x[2] or not lo <= s.n[int(x[0])] <= hi: continue
                if any(f".{m}." in "." + x[6] for m in MAJ[spec]) != majors: continue
                out[x[1]].append((x[2] / ct[max(0, bisect.bisect(ts, x[0] + s.S) - 1)][1], "tick" if x[5] else ""))
    return out
if __name__ == "__main__":
    for spec in FULL:
        for majors in (False, True):
            R, O = ref_hits(spec, majors), our_hits(spec, majors); K = [k for k in R if len(R[k]) >= 40 and len(O.get(k, ())) >= 5]
            if not K: continue
            rat = {k: med([a for a, _ in O[k]]) / med([a for a, _ in R[k]]) for k in K}; tick = {k: R[k][0][1] == "tick" for k in K}; base = {w: med([rat[k] for k in K if tick[k] == w]) for w in (False, True)}
            print(f"\n{spec}, {'inside' if majors else 'outside'} the majors: median ratio ours / references {base[False]:.2f} (direct), {base[True]:.2f} (periodic)\n  {'spell':36s}      references (n)                       ours (n)               | ratio  of spec")
            for k in sorted(K, key=lambda k: -len(R[k]) * med([a for a, _ in R[k]])):
                r, o = [a for a, _ in R[k]], [a for a, _ in O[k]]
                print(f"  {N.get(k, '?')[:26]:26s} {k:8d} {'tick' if tick[k] else 'hit ':4s} {med(r, .25):6.2f} {med(r):6.2f} {med(r, .75):6.2f} ({len(r):6d}) | {med(o, .25):6.2f} {med(o):6.2f} {med(o, .75):6.2f} ({len(o):4d}) | {rat[k]:5.2f} {rat[k] / base[tick[k]]:5.2f}{'  <<' if not .8 < rat[k] / base[tick[k]] < 1.25 else ''}")
            print("  in the references only: " + ", ".join(f"{N.get(k, k)} {k} ({len(v)})" for k, v in sorted(R.items(), key=lambda z: -len(z[1])) if len(v) >= 100 and k not in O)); print("  ours only: " + ", ".join(f"{N.get(k, k)} {k} ({len(v)})" for k, v in sorted(O.items(), key=lambda z: -len(z[1])) if len(v) >= 5 and k not in R))
