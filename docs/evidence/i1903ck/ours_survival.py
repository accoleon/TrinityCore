"""Per party: the first stand, each member's death within WINDOW_S of it, the party's first wipe and the highest route
pull it opened (Group.pull.pull result=pulling picker=route pull_n). Usage: ours_survival.py DB RUN WINDOW_S SUFFIX..."""
import json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); win = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
BASES = ["Viadok", "Kukokarn", "Tretrarreis", "Saedragliax", "Tuflashor"]
for suf in sys.argv[4:]:
    tank = inv.get("Viadok"[:12 - len(suf)] + suf)
    row = db.execute("SELECT t, json_extract(payload,'$.group') FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    grp = db.execute("SELECT json_extract(payload,'$.group') FROM event WHERE run_id=? AND guid=? AND feature='pull' AND json_extract(payload,'$.group') IS NOT NULL LIMIT 1", (run, tank)).fetchone()
    grp = grp[0] if grp else None
    top = db.execute("SELECT max(json_extract(payload,'$.pull_n')) FROM event WHERE run_id=? AND feature='pull' AND type='pull' AND json_extract(payload,'$.group')=? AND json_extract(payload,'$.result')='pulling' AND json_extract(payload,'$.picker')='route'", (run, grp)).fetchone()[0]
    wipe = db.execute("SELECT min(t) FROM event WHERE run_id=? AND feature='wipe' AND type='wipe' AND json_extract(payload,'$.group')=?", (run, grp)).fetchone()[0]
    if not row:
        print(f"{suf}: no stand; wipe {'yes' if wipe else 'no'}; top route pull {top}")
        continue
    t0 = row[0]
    deaths = []
    for base in BASES:
        g = inv.get(base[:12 - len(suf)] + suf)
        td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, g, t0)).fetchone()[0]
        if td and td - t0 <= win:
            deaths.append(f"{base} {(td - t0) / 1000:.1f}")
    print(f"{suf}: stand; deaths within {win/1000:.0f} s: {', '.join(deaths) or 'none'}; first wipe {f'+{(wipe - t0)/1000:.0f} s' if wipe and wipe >= t0 else ('before the stand' if wipe else 'none')}; top route pull {top}")
