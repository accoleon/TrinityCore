"""Per bot of an encounter: for each listed cooldown spell, casts inside the instance before the pull
(trash) and the first cast relative to the pull. usage: firstcast.py SQLITE ENC SPELLS_JSON"""
import json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
enc = int(sys.argv[2])
spells = json.load(open(sys.argv[3]))  # {spec_id: {spell_id: name}}
row = db.execute("select map, instance_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
mp, inst, opened, ended = row
out = []
for guid, name, spec in db.execute("select guid, name, spec from encounter_player where encounter=? order by spec, name", (enc,)):
    sp = spells.get(str(spec))
    if not sp: continue
    # instance entry: the bot's first event on the raid map within 20 min before the pull
    entry = db.execute("select min(t) from event where guid=? and map=? and t>=? and t<=?", (guid, mp, opened - 1200000, ended)).fetchone()[0] or opened
    for sid, sname in sp.items():
        ts = [t for (t,) in db.execute(
            "select t from event where guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') "
            "and json_extract(payload,'$.spell')=? and t>=? and t<=? order by t", (guid, int(sid), entry, ended))]
        pre = [round((t - opened) / 1000, 1) for t in ts if t < opened]
        boss = [round((t - opened) / 1000, 1) for t in ts if t >= opened]
        out.append({"bot": name, "spec": spec, "spell": int(sid), "name": sname, "trash_casts": len(pre),
                    "trash_t": pre[:6], "first_boss_s": boss[0] if boss else None, "boss_casts": len(boss),
                    "boss_t": boss[:6], "trash_window_s": round((opened - entry) / 1000, 1)})
json.dump(out, sys.stdout, indent=0)
