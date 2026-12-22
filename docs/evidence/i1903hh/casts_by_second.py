"""casts_by_second.py ours DB RUN | ref CODE: Arms' and Outlaw's rotation casts a member in 2 s steps after a bellow, and per minute by spell (the same spell names in both)."""
import collections, json, sqlite3, sys
SK = {"Auto Attack", "Melee", "Main Gauche", "Between the Eyes Damage"}; H = collections.defaultdict(lambda: [0] * 20); N = collections.Counter(); P = collections.defaultdict(collections.Counter); T = collections.Counter()
G = {"Arms": {12294: "Mortal Strike", 7384: "Overpower", 163201: "Execute", 281000: "Execute", 5308: "Execute", 772: "Rend", 845: "Cleave", 1464: "Slam", 260708: "Sweeping Strikes", 167105: "Colossus Smash", 262161: "Warbreaker", 227847: "Bladestorm", 446035: "Bladestorm", 436358: "Demolish", 6343: "Thunder Clap", 260643: "Skullsplitter", 376079: "Champion's Spear", 384318: "Thunderous Roar", 228920: "Ravager", 57755: "Heroic Throw"},
     "Outl": {193315: "Sinister Strike", 185763: "Pistol Shot", 2098: "Dispatch", 315341: "Between the Eyes", 315508: "Roll the Bones", 13877: "Blade Flurry", 271877: "Blade Rush", 51690: "Killing Spree", 381989: "Keep It Rolling", 8676: "Ambush", 430023: "Ambush", 441776: "Coup de Grace", 315496: "Slice and Dice", 1966: "Feint", 185311: "Crimson Vial", 1277933: "Vanish"}}
def add(k, bells, casts, end):
    for i, b in enumerate(bells):
        if b + 40 <= end: N[k] += 1
        for t, s in casts:
            if b + 40 <= end and 0 <= t - b < 40 and s in G[k]: H[k][int((t - b) // 2)] += 1
    for t, s in casts: P[k][G[k].get(s, "other")] += 1
if sys.argv[1] == "ours":
    c = sqlite3.connect(f"file:{sys.argv[2]}?mode=ro", uri=True); run = int(sys.argv[3]); nm = dict(c.execute("select guid,name from bot")); seen = set()
    for e, o, z in c.execute("select id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        g = [x for x, in c.execute("select guid from encounter_player where encounter=?", (e,))]
        if nm[g[0]][-2:] in seen: continue
        seen.add(nm[g[0]][-2:]); q = ",".join(map(str, g)); b = []
        for t, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') order by t", (run, o, z)):
            if not b or t / 1e3 - b[-1] > 15: b.append(t / 1e3)
        for x in g:
            k = {"Tret": "Arms", "Saed": "Outl"}.get(nm[x][:4])
            if not k: continue
            end = (c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t>?", (run, x, o)).fetchone()[0] or z) / 1e3; end = min(end, z / 1e3); T[k] += (end - o / 1e3) / 60
            add(k, b, [(t / 1e3, json.loads(p)["spell"]) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?", (run, x, o, end * 1e3))], end)
else:
    sys.path.insert(0, "/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp"); from lib import *
    for x in sys.argv[2:]:
        r = ref(x); act, ab = r.master(); pl = r.players(); rec = json.loads((ROOT / f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text()); p = next(p for p in rec["pulls"] if p["wow_encounter_id"] == 3207); lo, hi = p["fight_start_s"], p["fight_end_s"]; b = []
        for e in r.events("DamageTaken", "Friendlies", lo - 5, hi, check=False):
            t = r.fs(e["timestamp"])
            if e.get("abilityGameID") in (1234681, 1235125) and not e.get("tick") and (not b or t - b[-1] > 15): b.append(t)
        ca = [e for e in r.events("Casts", "Friendlies", lo, hi, check=False) if e.get("type") == "cast"]
        for a, v in pl.items():
            k = "Arms" if "Arms" in v["spec"] else "Outl" if "Outlaw" in v["spec"] else None
            if k: T[k] += (hi - lo) / 60; add(k, b, [(r.fs(e["timestamp"]), e["abilityGameID"]) for e in ca if e.get("sourceID") == a], hi); P[k + " other"].update(f"{ab.get(e['abilityGameID'])} {e['abilityGameID']}" for e in ca if e.get("sourceID") == a and e["abilityGameID"] not in G[k])
for k in ("Arms", "Outl"):
    if N[k]: print(k, "bellows", N[k], "casts a 2 s step", " ".join(f"{v / N[k]:.1f}" for v in H[k])); print("   a minute", {a: round(v / T[k], 1) for a, v in P[k].most_common(18)}, "sum", round(sum(v for a, v in P[k].items() if a != "other") / T[k], 1)); print("   ", dict(P[k + " other"].most_common(14)))
