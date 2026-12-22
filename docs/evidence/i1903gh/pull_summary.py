"""Per pull of The Hoardmonger: length, boss health at the end and at the first death, each death's damage, raid cooldowns.

usage: pull_summary.py DB RUN FIRST_ENCOUNTER LAST_ENCOUNTER
A death within 2 s of the pull (a boss swing at a member the teleport put in reach) is listed and not counted as first.
"""
import collections, json, sqlite3, sys
db, run, lo, hi = sys.argv[1], *map(int, sys.argv[2:5])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
name = dict(c.execute("select guid,name from bot"))
SPELL = {0: "melee", 1234681: "Ravenous Bellow", 1235125: "Hearty Bellow", 1234734: "Spoiled Supplies 1234734", 1234846: "Toxic Spores 1234846"}
RAID = {98008: "SpiritLink", 108280: "HealingTide", 97462: "RallyingCry"}
rows = c.execute("select id,opened_ms,ended_ms from encounter where id between ? and ? order by id", (lo, hi)).fetchall()
lengths, atfirst, causes = [], [], collections.Counter()
for e, o, z in rows:
    guids = [g for g, in c.execute("select guid from encounter_player where encounter=?", (e,))]
    q = ",".join(map(str, guids))
    deaths = c.execute(f"select t,guid from event where run_id=? and guid in({q}) and type='died' and t between ? and ? order by t", (run, o, (z or o + 400000))).fetchall()
    boss = c.execute(f"select t,json_extract(payload,'$.hp_to') from event where run_id=? and guid in({q}) and type='cast_verified' and t between ? and ? and json_extract(payload,'$.target_entry')=241812 order by t", (run, o, (z or o + 400000))).fetchall()
    top = 198195520
    def pct(t):
        seen = [h for tt, h in boss if tt <= t and h]
        return 100 * seen[-1] / top if seen else 100.0
    end = deaths[-1][0] if deaths else z
    cds = collections.defaultdict(list)
    for t, p in c.execute(f"select t,payload from event where run_id=? and guid in({q}) and feature='controller' and type='order' and t between ? and ? order by t", (run, o - 300000, end)):
        d = json.loads(p)
        if d["state"] == "fired" and d["spell"] in RAID:
            cds[RAID[d["spell"]]].append(round((t - o) / 1000))
    print(f"\n{name[guids[0]][-2:]} encounter {e}: {(end - o) / 1000:.0f} s, boss {pct(end):.0f} percent at the end | {dict(cds)}")
    first = True
    for t, g in deaths:
        taken = collections.Counter()
        for p, in c.execute("select payload from event where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken'", (run, g, t - 6000, t)):
            d = json.loads(p); taken[SPELL.get(d["spell"], d["spell"])] += d.get("original", 0)
        what = ", ".join(f"{k} {v / 1000:.0f}k" for k, v in taken.most_common(3))
        print(f"  {(t - o) / 1000:6.1f} s {name[g]:14} boss {pct(t):3.0f}  {what}")
        if first and t - o > 2000:
            first = False; atfirst.append((round(pct(t)), round((t - o) / 1000))); causes[taken.most_common(1)[0][0] if taken else "?"] += 1
    lengths.append(round((end - o) / 1000))
med = lambda v: sorted(v)[len(v) // 2] if len(v) % 2 else sum(sorted(v)[len(v) // 2 - 1:len(v) // 2 + 1]) / 2
print(f"\npulls {len(rows)}; median length {med(lengths)} s; first death: median {med([s for _, s in atfirst])} s, boss {med([p for p, _ in atfirst])} percent; first deaths by most damage in 6 s: {dict(causes)}")
