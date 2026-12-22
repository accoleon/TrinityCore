"""bellow_notes.py DB RUN: over a wave's first pulls: raid cooldown orders fired 4 s before to 7 s after a bellow's first hit, the healer's casts in the 5 s before a bellow."""
import collections, json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); nm = dict(c.execute("select guid,name from bot"))
RAID = {98008: "Spirit Link", 108280: "Healing Tide", 97462: "Rallying Cry"}
reached = collections.Counter(); answered = collections.defaultdict(collections.Counter); none = collections.Counter(); before = collections.defaultdict(collections.Counter)
seen = set(); parties = 0
for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
    g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]
    if nm[g[0]][-2:] in seen: continue
    seen.add(nm[g[0]][-2:]); parties += 1; q = ",".join(map(str, g)); b = []
    for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
        if not b or t - b[-1] > 15000: b.append(t)
    ev = [(t, x, json.loads(p)) for t, x, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='cast_verified' order by t", (run, o, z))]
    fired = [(t, json.loads(p)["spell"]) for t, p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='controller' and type='order' and payload like '%\"state\":\"fired\"%' and payload like '%group_cooldown%'", (run, o, z))]
    kuko = next(x for x in g if nm[x].startswith("Kuko"))
    for i, t in enumerate(b, 1):
        reached[i] += 1; cds = {RAID[sp] for tt, sp in fired if sp in RAID and t - 4000 <= tt <= t + 7000}
        for n in cds: answered[i][n] += 1
        none[i] += not cds
        for tt, x, p in ev:
            if x == kuko and t - 5000 <= tt < t: before[i][p.get("spell_name") or p.get("spell")] += 1
for i in sorted(reached): print(f"bellow {i}: reached by {reached[i]}, without a raid cooldown {none[i]}, {dict(answered[i])}; healer's casts in the 5 s before: {before[i].most_common(6)}")
