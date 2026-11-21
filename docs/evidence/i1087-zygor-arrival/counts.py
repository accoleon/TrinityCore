import sqlite3, sys
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
q = lambda s, *a: c.execute(s, a).fetchall()
for run in [int(a) for a in sys.argv[2:]]:
    print(f"-- run {run}")
    for guid, name in ((43, 'Vpdkrune'), (44, 'Vpdkrunf')):
        for step in (34, 35):
            rows = q("select type, x, y, z, payload from event where run_id=? and guid=? and subsystem='Guide' and feature='step' and type in ('open','done') and json_extract(payload,'$.step')=? order by id", run, guid, step)
            print(name, f"step {step}:", len([r for r in rows if r[0]=='open']), "open,", len([r for r in rows if r[0]=='done']), "done",
                  "; done at", ["(%.2f, %.2f, %.2f)" % r[1:4] for r in rows if r[0]=='done'])
        sk = q("select payload from event where run_id=? and guid=? and subsystem='Guide' and feature='cursor' and type='skipped'", run, guid)
        print(name, "cursor.skipped:", [s[0][-40:] for s in sk])
        ti = q("select count(*) from event where run_id=? and guid=? and subsystem='Guide' and feature='quest' and type='turned_in' and json_extract(payload,'$.quest')=12657 and json_extract(payload,'$.entry')=28444 and json_extract(payload,'$.to')='npc'", run, guid)
        ea = q("select count(*) from event where run_id=? and guid=? and payload like '%turnin_ender_away%'", run, guid)
        print(name, "turned_in 12657 to npc 28444:", ti[0][0], "; turnin_ender_away:", ea[0][0])
