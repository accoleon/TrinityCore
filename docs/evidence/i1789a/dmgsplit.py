import sqlite3, sys, collections
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2])
for eid, opened, inst in db.execute("select id, opened_ms, instance_id from encounter where encounter_id=3421 and opened_ms>? order by id", (since,)).fetchall():
    guids = [g for (g,) in db.execute("select guid from encounter_player where encounter=?", (eid,))]
    gl = ",".join(map(str, guids))
    bins = collections.Counter(); tgt = collections.Counter()
    for t, tname, amt in db.execute(f"select t, json_extract(payload,'$.target'), json_extract(payload,'$.amount') from event where subsystem='Combat' and feature='damage' and type='done' and guid in ({gl}) and t between ? and ?", (opened - 0, opened + 20000)):
        bins[(t - opened) // 5000] += amt or 0
        tgt[tname] += amt or 0
    pre = db.execute(f"select sum(json_extract(payload,'$.amount')) from event where subsystem='Combat' and feature='damage' and type='done' and guid in ({gl}) and t between ? and ? and json_extract(payload,'$.target') in ('Vexhul','Ithraz')", (opened - 5000, opened)).fetchone()[0]
    print(eid, "bins(M):", [round(bins[i] / 1e6, 1) for i in range(4)], "targets:", {k: round(v / 1e6, 1) for k, v in tgt.most_common(4)}, "twins dmg 5s before open:", pre)
