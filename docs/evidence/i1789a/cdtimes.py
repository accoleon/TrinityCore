import sqlite3, sys, collections, statistics
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2]); enc = int(sys.argv[3]) if len(sys.argv) > 3 else 3421
times = collections.defaultdict(list)
for eid, opened in db.execute("select id, opened_ms from encounter where encounter_id=? and opened_ms>?", (enc, since)).fetchall():
    gl = ",".join(str(g) for (g,) in db.execute("select guid from encounter_player where encounter=?", (eid,)))
    seen = set()
    for g, t, sp in db.execute(f"select guid, t, json_extract(payload,'$.spell') from event where subsystem='Combat' and feature='rotation' and type='cast_verified' and guid in ({gl}) and t between ? and ? order by t", (opened - 6000, opened + 25000)):
        if sp in (80353, 2825, 32182, 190319, 365350, 12472, 194223, 102560, 391528, 31884, 1719, 107574, 384352, 114050, 228260, 391109, 51533, 1227280, 191634):
            if (g, sp) in seen:
                continue
            seen.add((g, sp)); times[sp].append((t - opened) / 1000.0)
for sp, v in sorted(times.items()):
    print(sp, "n", len(v), "median %.1f" % statistics.median(v), "min %.1f max %.1f" % (min(v), max(v)))
