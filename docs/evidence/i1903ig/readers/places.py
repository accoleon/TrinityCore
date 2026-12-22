"""places.py DB RUNS: at each first pull of The Hoardmonger, what the places that test for a boss did: casts of the healer, own defensives with the driver a boss ability,
the predicted hits the defensive lane planned for, tank target changes, victims left out of sight, and the raid cooldown presses. Counts a pull and a minute."""
import collections, json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); runs = sys.argv[2]
HEAL = {1064: "Chain Heal", 77472: "Healing Wave", 8004: "Healing Surge", 61295: "Riptide", 73685: "Unleash Life"}
RAID = {97462: "Rallying Cry", 98008: "Spirit Link", 108280: "Healing Tide"}
first = {}
for e, run, a, b, res in c.execute(f"select id,run_id,opened_ms,ended_ms,result from encounter where run_id in({runs}) and encounter_id=3207 order by opened_ms").fetchall():
    m = {g: (n, cl) for g, n, cl in c.execute("select guid,name,class from encounter_player where encounter=?", (e,))}
    if m and frozenset(m) not in first: first[frozenset(m)] = (e, run, a, b, res, m)
T = collections.Counter(); secs = 0; mana = []
for e, run, a, b, res, m in sorted(first.values()):
    q = ",".join(map(str, m)); C = collections.Counter(); died = c.execute(f"select min(t) from event where run_id=? and guid in({q}) and type='died' and t between ? and ?", (run, a, b)).fetchone()[0]
    end = min(b, died or b); secs += (end - a) / 1e3
    for g, f, ty, p in c.execute(f"select guid,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature in('timeline','rotation','target','controller','cooldown','potion')", (run, a, end)):
        j = json.loads(p); s = j.get("spell")
        if ty in ("cast_verified", "cast_unverified") and j.get("why") not in ("proc", "triggered"):
            if s in HEAL: C["heal " + HEAL[s]] += 1
        if ty == "defensive" and f == "timeline" and s: C[f"own defensive by_ability={j['by_ability']}"] += 1; C[f"  {j['spell_name']} {j['by_ability']}"] += 1
        if ty == "defensive_hit": C["planned predicted hit"] += 1
        if ty in ("tank_pack", "sight_blocked", "priority_enemy", "guard_caster"): C[ty] += 1
    name = next(n for n, _ in m.values()); k = name[-2:]
    print(f"{k} {res} {(b - a) / 1e3:.0f} s, first death {'-' if not died else round((died - a) / 1e3)}")
    T += C
print(f"{len(first)} first pulls, {secs:.0f} s until the first death; a minute:")
for k, v in sorted(T.items()): print(f"  {k}: {v} ({v / secs * 60:.2f})")
