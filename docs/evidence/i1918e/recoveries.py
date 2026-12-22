"""Every recovery of the extracted rows (deaths.sqlite), its phases and the seconds to the next pull.

usage: recoveries.py deaths.sqlite [--list]
One recovery: Group.recovery.start to its resume (or the log's end), by group and instance. Phases, in s from the first death:
  release  the last member stood up (revived)         hold   end of the last wipe hold        arrived the last run-back arrived
  resume   the recovery's resume                      pull   the next `pulling` row after the resume
way back per death: battle_res / res / entrance, the seconds from died to revived."""
import collections, json, sqlite3, statistics as st, sys
db = sqlite3.connect(sys.argv[1]); listing = "--list" in sys.argv
rows = collections.defaultdict(list); inst_of = {}
for src, run, t, name, sub, f, ty, p in db.execute("select src,run,t,name,sub,feature,type,payload from event order by t"):
    d = json.loads(p); i = d.get("instance_id")
    if name and len(name) > 2: key = (src, run, name[-2:])
    else: continue
    rows[key].append((t / 1000, name, sub, f, ty, d))
med = lambda v: round(st.median(v), 1) if v else None
R = []; ways = collections.defaultdict(list); roles = {}
for key, ev in rows.items():
    dead = {}; res = {}; cur = None
    for t, n, s, f, ty, d in ev:
        if f == "death" and ty == "died": dead[n] = t
        if f == "rotation" and ty == "resurrect" and d.get("what") == "raised": res[d["target"]] = (t, d.get("in_combat"))
        if f == "death" and ty == "revived" and n in dead:
            kind = "entrance" if d.get("where", d.get("kind", d.get("method", ""))) == "dungeon_entrance" or "at_x" in d else ("battle_res" if res.get(n, (0, 0))[1] and t - res[n][0] < 15 else "res")
            ways[kind].append(t - dead.pop(n)); 
            if cur: cur["ways"].append(kind); cur["release"] = t - cur["t0"]
        if f == "recovery":
            if ty == "start":
                cur = dict(key=key, t0=t, ways=[], wipe=False, reloc=0, skip=0, deaths=0, tank=False, combat=d.get("in_combat")); R.append(cur)
            elif cur:
                if ty == "point" and d.get("why") == "wipe": cur["wipe"] = True; cur["wiped"] = t - cur["t0"]
                if ty == "relocated": cur["reloc"] += 1
                if ty == "skip": cur["skip"] += 1
                if ty == "wipe_hold_end": cur["hold"] = t - cur["t0"]
                if ty == "arrived": cur["arrived"] = t - cur["t0"]
                if ty == "resume_state" and d.get("state") == "wait": cur.setdefault("waits", 0); cur["waits"] += 1
                if ty == "resume": cur["resume"] = t - cur["t0"]; cur["bound"] = d.get("bound")
        if cur and f == "death" and ty == "died" and "resume" not in cur: cur["deaths"] += 1
        if cur and "resume" in cur and f == "pull" and ty == "pull" and d.get("result") == "pulling": cur["pull"] = t - cur["t0"]; cur = None
print("way back, s from the death to standing up: " + ", ".join(f"{k} n={len(v)} median {med(v)} max {max(v):.0f}" for k, v in ways.items()))
for w in (False, True):
    X = [r for r in R if r["wipe"] == w]
    print(f"{'wipe' if w else 'no wipe'}: {len(X)} recoveries, {sum('resume' in r for r in X)} resumed, {sum(bool(r.get('bound')) for r in X)} by the 240 s bound, relocated {sum(r['reloc'] for r in X)} in {sum(r['reloc'] > 0 for r in X)}")
    for k in ("wiped", "release", "hold", "arrived", "resume", "pull"):
        v = [r[k] for r in X if k in r]
        if v: print(f"   {k:8s} n={len(v):3d} median {med(v):6} max {max(v):.0f}")
    if w:
        for lab, sel in (("with a relocation", lambda r: r["reloc"]), ("without", lambda r: not r["reloc"])):
            v = [r["resume"] for r in X if "resume" in r and sel(r)]; print(f"   resume {lab}: n={len(v)} median {med(v)}")
if listing:
    for r in R: print(r["key"], {k: (round(v, 1) if isinstance(v, float) else v) for k, v in r.items() if k not in ("key", "t0")})
