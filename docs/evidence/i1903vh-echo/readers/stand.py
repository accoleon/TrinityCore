"""Where the members stand between the Echoes: stand.py --logs logs.pkl | stand.py DIR... Per role: yards to the nearest standing Echo, share of
time in melee reach of Nalorakk (10.9 yd), seconds from an own drop to the first time back in melee reach, nearest other Echo to a drop, how
many Echoes stand within 10 yd of a drop, the casts of Charge/Leap/Shadowstep in the 5 s after the drop, defensives in 5 s before and 8 s after."""
import sys, pickle, math, bisect, sqlite3, re, collections as C, statistics as S, json
SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety"}
near = C.defaultdict(list); mel = C.defaultdict(lambda: [0, 0]); back = C.defaultdict(list); gap = []; within = []; rush = C.Counter(); drops = C.Counter(); defs = C.defaultdict(C.Counter)
RUSH = {100: "Charge", 6544: "Heroic Leap", 36554: "Shadowstep", 2983: "Sprint", 195457: "Grappling Hook"}
DEF = {5277: "Evasion", 1966: "Feint", 31224: "Cloak of Shadows", 185311: "Crimson Vial", 118038: "Die by the Sword", 97462: "Rallying Cry", 190456: "Ignore Pain", 6940: "Blessing of Sacrifice", 1022: "Blessing of Protection", 498: "Divine Protection", 642: "Divine Shield", 108271: "Astral Shift", 48707: "Anti-Magic Shell", 108416: "Dark Pact", 45438: "Ice Block", 342245: "Alter Time"}
def feed(role, pos, bossat, D, casts, end):
    """pos: spec -> [(t,x,y)] seconds; D: [(t,x,y,spec)]; casts: spec -> [(t,spell)]"""
    for sp, v in pos.items():
        prev = None
        for t, x, y in v:
            if prev and t - prev < .5: continue
            prev = t
            e = [math.dist((x, y), q[1:3]) for q in D if 2.1 < t - q[0] < 88]
            if e: near[sp].append(min(e))
            b = bossat(t)
            if b: mel[sp][0] += math.dist((x, y), b) <= 10.9; mel[sp][1] += 1
    for i, q in enumerate(D):
        o = [math.dist(q[1:3], r[1:3]) for r in D if r is not q and -88 < r[0] - q[0] <= .5]
        if o: gap.append(min(o)); within.append(sum(x < 10 for x in o))
        drops[q[3]] += 1
        for t, s in casts.get(q[3], []):
            if 0 <= t - q[0] < 5 and s in RUSH: rush[q[3], RUSH[s]] += 1
            if -5 <= t - q[0] < 8 and s in DEF: defs[q[3]][DEF[s]] += 1
        for t, x, y in pos.get(q[3], []):
            if t < q[0]: continue
            b = bossat(t)
            if b and math.dist((x, y), b) <= 10.9: back[q[3]].append(t - q[0]); break
def track(v, tol):
    v.sort(); ts = [x[0] for x in v]
    def at(t):
        i = bisect.bisect(ts, t); c = [v[j] for j in (i - 1, i) if 0 <= j < len(v) and abs(v[j][0] - t) <= tol]
        return min(c, key=lambda x: abs(x[0] - t))[1:] if c else None
    return at
n = 0
if sys.argv[1] == "--logs":
    for rid, r in pickle.load(open(sys.argv[2], "rb")).items():
        if r["lv"] < 18: continue
        ev, pl = r["ev"], r["pl"]
        ms = sorted({e["timestamp"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860}); 
        if not ms: continue
        boss = next(e["sourceID"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860); st = ms[-1]
        for t in reversed(ms):
            if st - t > 90000: break
            st = t
        z = st - 9000; T = lambda e: (e["timestamp"] - z) / 1000; pos = C.defaultdict(list); bp = []; casts = C.defaultdict(list); n += 1
        for k in ev:
            for e in ev[k]:
                if T(e) < 0 or "x" not in e: continue
                w = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID")
                if w in pl: pos[pl[w][2]].append((T(e), e["x"] / 100, e["y"] / 100))
                elif w == boss: bp.append((T(e), e["x"] / 100, e["y"] / 100))
        for e in ev["Casts", "Friendlies"]:
            if e.get("sourceID") in pl and e["type"] == "cast" and T(e) > 0: casts[pl[e["sourceID"]][2]].append((T(e), e["abilityGameID"]))
        for v in pos.values(): v.sort()
        at = {s: track(v, 1.5) for s, v in pos.items()}; D = []
        for e in ev["Debuffs", "Friendlies"]:
            if e.get("abilityGameID") == 1242869 and e["type"] == "removedebuff" and T(e) > 0 and e["targetID"] in pl:
                s = pl[e["targetID"]][2]; p = at[s](T(e)) if s in at else None
                if p: D.append((T(e), *p, s))
        feed(None, pos, track(bp, 6), D, casts, 0)
else:
    for d in sys.argv[1:]:
        c = sqlite3.connect(f"file:{d}/set.sqlite?mode=ro", uri=True)
        log = [(int(m[1]), int(m[2]), m[3]) for m in (re.match(r"INFO \[(\d+)\] i(\d+) (.*)", l) for l in open(f"{d}/Server.log", errors="replace")) if m]
        for run, inst, op, en in c.execute("select run_id,instance_id,opened_ms,ended_ms from encounter where encounter_id=3209 and result='kill'").fetchall():
            k = c.execute("select id from keystone_run where run_id=? and instance_id=?", (run, inst)).fetchone()[0]; mem = {g: (nm, SP.get(s, str(s))) for g, nm, s in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (k,))}
            eng = [t for t, i, x in log if i == inst and "engaged by" in x and "Nalorakk" in x][-1]; by = {v[0]: v[1] for v in mem.values()}; pos = {}; casts = C.defaultdict(list); n += 1
            for g, (nm, s) in mem.items():
                pos[s] = [((t - op) / 1000, x / 100, y / 100) for t, x, y in c.execute("select t,x,y from member_sample where guid=? and t between ? and ? order by t", (g, op, en))]
                for t, p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_unverified')", (g, op, en)): casts[s].append(((t - op) / 1000, json.loads(p).get("spell")))
                for t, p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and type='move_ability'", (g, op, en)):
                    j = json.loads(p)
                    if j.get("result") == "ok": casts[s].append(((t - op) / 1000, j.get("spell")))
            bp = [((t - op) / 1000, x / 100, y / 100) for t, x, y in c.execute("select t,x,y from creature_sample s join unit u on u.id=s.unit where s.instance_id=? and s.run_id=? and u.entry=246404 and t between ? and ?", (inst, run, op, en))]
            D = []
            for t, i, x in log:
                m = re.search(r"mark expires on (\w+) at \(([-\d.]+), ([-\d.]+)\).*247301", x) if i == inst and t >= eng else None
                if m and m[1] in by: D.append(((t - eng) / 1000, float(m[2]), float(m[3]), by[m[1]]))
            feed(None, pos, track(bp, 3), D, casts, 0)
q = lambda v, p: sorted(v)[int(p * (len(v) - 1))] if v else float("nan")
print("fights", n, "| nearest other Echo to a drop p10 %.1f median %.1f, others within 10 yd %.2f" % (q(gap, .1), q(gap, .5), S.mean(within) if within else 0))
for s in sorted(near, key=lambda s: -len(near[s])):
    if drops[s] < 3 and s not in SP.values(): continue
    print("  %-10s nearest Echo p5 %.1f p25 %.1f median %.1f, under 4.5 yd %.1f %% | in melee %.0f %% | drops a fight %.1f, back in melee after median %.1f p90 %.1f s | %s | %s" % (s, q(near[s], .05), q(near[s], .25), q(near[s], .5), 100 * sum(x < 4.5 for x in near[s]) / len(near[s]), 100 * mel[s][0] / max(1, mel[s][1]), drops[s] / n, q(back[s], .5), q(back[s], .9), {k[1]: round(v / drops[s], 2) for k, v in rush.items() if k[0] == s}, {k: round(v / drops[s], 2) for k, v in defs[s].most_common(4)}))
