import sqlite3, sys, collections, statistics
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2])
MELEE = {70, 72, 71, 263, 104, 250}
agg = collections.defaultdict(list); dmg5 = collections.defaultdict(list)
for eid, opened in db.execute("select id, opened_ms from encounter where encounter_id=3470 and opened_ms>? order by id", (since,)).fetchall():
    for guid, name, role, spec in db.execute("select guid, name, role, spec from encounter_player where encounter=?", (eid,)).fetchall():
        if role == "healer":
            continue
        kind = "melee" if spec in MELEE else "ranged"
        r = db.execute("select min(t), sum(case when t < ? then json_extract(payload,'$.amount') else 0 end) from event where guid=? and subsystem='Combat' and feature='damage' and type='done' and t between ? and ?",
                       (opened + 5000, guid, opened, opened + 20000)).fetchone()
        if r[0]:
            agg[(kind, spec)].append((r[0] - opened) / 1000.0)
            dmg5[(kind, spec)].append((r[1] or 0) / 1e6)
for k in sorted(agg):
    print(k, "first hit median %.2f s" % statistics.median(agg[k]), "dmg 0-5 s median %.2f M" % statistics.median(dmg5[k]), "n", len(agg[k]))
