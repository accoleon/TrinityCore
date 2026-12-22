"""throw_compare.py ours DB RUN | ref CODE...: each Hearty Bellow's boss place, the members' places before and 1.3 s after it against the cone of the slam
before it (axis: the boss to the slam's target as its cast begins), and the Bonespiked hits in the 3 s after it."""
import collections, json, math, sqlite3, statistics as st, sys
B, SP, SL = 1235125, 1235405, 1235129; rows = []; slams = []
def off(a, b): return abs(math.degrees(math.remainder(a - b, 2 * math.pi)))
def bear(p, q): return math.atan2(q[1] - p[1], q[0] - p[0])
def near(v, t, w=1.5):
    k = [q for q in v if abs(q[0] - t) <= w]; return min(k, key=lambda q: abs(q[0] - t))[1:3] if k else None
def fight(name, pos, role, bellows, slam, spikes, tag):
    """bellows [(t, boss)], slam [(t, boss, target)], spikes {member: [t]}"""
    for t, bp in bellows:
        s = [q for q in slam if q[0] < t]
        if not s: continue
        s = s[-1]; tp = near(pos[s[2]], s[0]) if s[2] in pos else None
        if not tp: continue
        axis = bear(s[1], tp)
        for m in pos:
            a, z = near(pos[m], t - .3, 1.2), near(pos[m], t + 1.4, .8)
            if not a or not z or not bp: continue
            n = sum(0 <= q - t < 3 for q in spikes[m])
            inside = lambda p: off(bear(s[1], p), axis) <= 60 and math.dist(s[1], p) <= 34
            away = (bp[0] + (a[0] - bp[0]) / max(.1, math.dist(a, bp)) * (math.dist(a, bp) + 20.5), bp[1] + (a[1] - bp[1]) / max(.1, math.dist(a, bp)) * (math.dist(a, bp) + 20.5))
            rows.append((tag, name, role[m], math.dist(bp, a), math.dist(a, z), inside(a), inside(z), inside(away), n, math.dist(bp, s[1]), off(bear(bp, a), axis), math.degrees(axis), t))
if sys.argv[1] == "ours":
    c = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True); run = int(sys.argv[3]); nm = dict(c.execute("select guid,name from bot")); seen = set()
    for e, inst, o, z in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]; k = nm[g[0]][-2:]
        if k in seen: continue
        seen.add(k); pos = {x: [(t / 1e3, a, b) for t, a, b in c.execute("select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null", (run, x, o, z))] for x in g}
        byname = {nm[x][:4]: x for x in g}; bl, sl = [], []; sp = collections.defaultdict(list)
        for t, p in c.execute("select t,payload from event where run_id=? and type='enemy_cast_begin' and t between ? and ? and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1235129,%') order by t", (run, o, z)):
            d = json.loads(p)
            if d["instance_id"] != inst: continue
            if d["spell"] == B: bl.append((t / 1e3 + 3, (d["caster_x"], d["caster_y"])))
            else: sl.append((t / 1e3, (d["caster_x"], d["caster_y"]), byname.get((d.get("victim") or "")[:4])))
        for x in g:
            for t, in c.execute("select t from event where run_id=? and guid=? and type='taken' and t between ? and ? and payload like '%\"spell\":1235405,%'", (run, x, o, z)): sp[x].append(t / 1e3)
        fight(k, pos, {x: {"Viad": "tank", "Kuko": "healer", "Tret": "melee-Arms", "Tufl": "melee", "Saed": "melee"}[nm[x][:4]] for x in g}, bl, sl, sp, "ours")
else:
    sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
    for x in sys.argv[2:]:
        r = ref(x); act, ab = r.master(); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]
        boss = {a for a, v in act.items() if v.get("gameID") == 241812}; ev = lambda k, w: r.events(k, w, lo - 5, hi, check=False); dt = ev("DamageTaken", "Friendlies"); ec = ev("Casts", "Enemies"); pos = collections.defaultdict(list)
        for e in dt + ev("DamageTaken", "Enemies") + ev("Casts", "Friendlies") + ev("Healing", "Friendlies"):
            if "x" in e: pos[e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID")].append((r.fs(e["timestamp"]), e["x"] / 100, e["y"] / 100))
        bp = lambda t: next((near(pos[b], t, 3) for b in boss if near(pos[b], t, 3)), None); hits = []; sp = collections.defaultdict(list); tank = next(a for a, v in pl.items() if v["role"] == "tank")
        for e in dt:
            t = r.fs(e["timestamp"])
            if e.get("abilityGameID") == B and not e.get("tick") and (not hits or t - hits[-1] > 15): hits.append(t)
            if e.get("abilityGameID") == SP: sp[e["targetID"]].append(t)
        sl = [(r.fs(e["timestamp"]), bp(r.fs(e["timestamp"])), e.get("targetID") if e.get("targetID") in pl else tank) for e in ec if e.get("abilityGameID") == SL and e["type"] == "begincast"]
        fight(f"+{RUNS[x]}", {a: pos[a] for a in pl}, {a: {"tank": "tank", "healer": "healer"}.get(v["role"], "melee-Arms" if "Arms" in v["spec"] else "melee") for a, v in pl.items()}, [(t, bp(t - .5)) for t in hits], [s for s in sl if s[1]], sp, "ref")
f = lambda v, i: round(st.median(q[i] for q in v), 1) if v else None
for w in ("all", "tank", "healer", "melee", "melee-Arms"):
    r = [q for q in rows if w in ("all", q[2])]; h = [q for q in r if q[8]]
    print(f"{w}: member-bellows {len(r)}, with a Bonespiked hit in 3 s {len(h)}; from the boss {f(r, 3)} yd, thrown {f(r, 4)}; in the slam's cone before {sum(q[5] for q in r)}, after {sum(q[6] for q in r)}, straight throw line's end {sum(q[7] for q in r)}; the hit ones before {sum(q[5] for q in h)}, after {sum(q[6] for q in h)}")
one = {(q[1], q[12]): q for q in rows}.values()
print("boss at the bellow to the slam spot, yd:", collections.Counter(round(q[9]) for q in one).most_common(8)); print("slam axis, degrees:", sorted(round(q[11]) for q in one))
w = [q for q in rows if q[5] and q[7]]; print("whole throw line in the cone:", len(w), "hit", sum(bool(q[8]) for q in w), "| start in, line's end out:", sum(q[5] and not q[7] for q in rows), "hit", sum(bool(q[8]) for q in rows if q[5] and not q[7]), "| start out:", sum(not q[5] for q in rows), "hit", sum(bool(q[8]) for q in rows if not q[5]))
