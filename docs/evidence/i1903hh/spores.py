"""spores.py ours DB RUN | ref CODE...: mushrooms taken (Toxic Spores applications outside Putrid Burst) a minute by member."""
import collections, json, sqlite3, sys
if sys.argv[1] == "ours":
    c = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True); run = int(sys.argv[3]); nm = dict(c.execute("select guid,name from bot")); seen = set(); C = collections.Counter(); T = 0
    for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]
        if nm[g[0]][-2:] in seen: continue
        seen.add(nm[g[0]][-2:]); q = ",".join(map(str, g)); T += (z - o) / 6e4
        for x, p in c.execute(f"select guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='order' and payload like '%\"spell\":1234740,%' and payload like '%\"state\":\"landed\"%'", (run, o, z)): C[nm[x][:4]] += 1
    print("ours, soak orders landed a minute", {k: round(v / T, 2) for k, v in C.most_common()}, "minutes", round(T, 1))
else:
    sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
    for x in sys.argv[2:]:
        r = ref(x); act, ab = r.master(); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]; L = (hi - lo) / 60
        dt = r.events("DamageTaken", "Friendlies", lo - 5, hi, check=False); burst = Counter(pl[e["targetID"]]["spec"].split("-")[-1] for e in dt if e.get("abilityGameID") == 1245593 and e.get("targetID") in pl)
        # one mushroom: a first Toxic Spores tick, or a tick whose size shows one stack more
        n = Counter(); last = {}
        try: db = [e for e in r.events("Debuffs", "Friendlies", lo - 5, hi, check=False) if e.get("abilityGameID") == 1234846 and e["type"] in ("applydebuff", "applydebuffstack")]
        except BaseException as q: db = []
        for e in db:
            if e.get("targetID") in pl: n[pl[e["targetID"]]["spec"].split("-")[-1]] += 1
        tk = Counter(pl[e["targetID"]]["spec"].split("-")[-1] for e in dt if e.get("abilityGameID") == 1234846 and e.get("targetID") in pl)
        print(f"+{RUNS[x]}", "applications a minute", {k: round(v / L, 2) for k, v in n.most_common()}, "| spore ticks a minute", {k: round(v / L, 1) for k, v in tk.most_common()}, "| Putrid Burst hits", dict(burst))
