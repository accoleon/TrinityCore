#!/usr/bin/env python3
"""The wave's keys: every death with second, killer, cause and return; every member under a harmful periodic effect out of combat below 80 percent with
the seconds to its next heal; every resurrection with the member's life after it; the starts of the two bosses.
usage: recovery.py EVENTS.SQLITE"""
import collections, json, sqlite3, sys

NANEA, NALORAKK = 244889, 241816
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True, timeout=30)
run = db.execute("select max(run_id) from keystone_run").fetchone()[0]
for key, inst, start, ended in db.execute("select id, instance_id, started_ms, coalesce(ended_ms, 0) from keystone_run where run_id=? order by id", (run,)).fetchall():
    who = dict(db.execute("select guid, name from keystone_member where keystone_run=?", (key,)))
    label = next(iter(who.values()))[-2:]
    ids = ",".join(map(str, who))
    last = db.execute("select max(t) from member_sample where instance_id=? and run_id=?", (inst, run)).fetchone()[0] or start
    rows = db.execute("select t, guid, feature, type, payload from event_row where run_id=? and guid in (%s) and t>=? and ((feature='death' and type in "
                      "('died','revived','resurrection_waited')) or type in ('fight_end','engage','aftercare') or (feature='recovery' and type='call')) order by t, id" % ids, (run, start)).fetchall()
    print("== %s seconds %.0f" % (label, (last - start) / 1000))
    boss = db.execute("select u.entry, u.name, min(c.begin_ms), max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.boss=1 "
                      "group by u.entry order by 3", (run, inst)).fetchall()
    print("   bosses", [(n, round((b - start) / 1000), e and round((e - start) / 1000)) for _, n, b, e in boss])
    care = collections.Counter()
    for t, guid, feature, kind, payload in rows:
        d = json.loads(payload)
        second = (t - start) / 1000
        if kind == "aftercare":
            care[d["what"]] += 1
        elif feature == "death":
            print("   %.1f %s %s %s" % (second, who[guid], kind, {"died": "%s hp_before %.0f" % (d.get("killer_name"), d.get("hp_before", 0)),
                  "revived": "%s dead_ms %s" % (d.get("how"), d.get("dead_ms")), "resurrection_waited": "waited %s" % d.get("ms")}[kind]))
        elif feature == "recovery":
            print("   %.1f %s call %s dead_ms %s carrier %s charges %s" % (second, who[guid], d["call"], d["dead_ms"], bool(d["carrier"]), d["charges"]))
    print("   aftercare", dict(care))
    # Periodic ticks out of combat: member samples hold the combat flag in bit 1 (value 2).
    seen = {}
    for t, guid, spell, removed, hp, most in db.execute("select t, guid, spell, health_removed, hp, max_hp from damage_taken where run_id=? and instance_id=? and "
                                                        "kind='periodic' and guid in (%s) and t>=? order by t" % ids, (run, inst, start)):
        near = db.execute("select type from event_row where guid=? and t<=? and type in ('engage','fight_end') order by t desc limit 1", (guid, t)).fetchone()
        if not near or near[0] != "fight_end" or not hp or hp / most >= .8 or t - seen.get(guid, 0) < 5000:
            continue
        seen[guid] = t
        heal = db.execute("select min(t) from heal_done where run_id=? and target in (select id from unit where low=? and guid like 'Player%') and t>=? and effective>0".replace("'Player%'", "'Player%'"),
                          (run, guid, t)).fetchone()[0]
        print("   BLEED %.1f %s spell %s hp %.0f heal_after %s" % ((t - start) / 1000, who[guid], spell, 100 * hp / most, None if heal is None else round((heal - t) / 1000, 1)))
