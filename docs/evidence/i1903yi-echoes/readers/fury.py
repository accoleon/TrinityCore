"""fury.py ARCHIVE.sqlite...: each Fury of the War God of our Nalorakk fights in which another creature swings at the tank: its swings and the
health it takes, seconds of a charge plan with the tank held, the tank's farthest yards from Zul'jarra's barrier side (its yards walked), screams."""
import json, sqlite3, sys
for path in sys.argv[1:]:
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True); n = bad = heldn = 0; print(path.split('/')[-1])
    for e, i, r, a, b in db.execute('select id,instance_id,run_id,opened_ms,ended_ms from encounter where encounter_id=3209 order by instance_id').fetchall():
        tank, name = db.execute("select guid,name from encounter_player where encounter=? and spec=250", (e,)).fetchone()
        plans = [(t, json.loads(p)) for t, p in db.execute("select t,payload from event_row where instance_id=? and run_id=? and feature='avoid' and t between ? and ? and payload like '%block_plan%'", (i, r, a, b))]
        run = [(t, p) for t, p in plans if p['runners'] > 0 and p['prepared'] == 0]; furies = []
        for t, p in run:
            if not furies or t - furies[-1][1] > 20000: furies.append([t, t, 0])
            furies[-1][1] = t; furies[-1][2] += 'first held' in p['members']
        for x, y, held in furies:
            sw = db.execute("select count(*),coalesce(sum(health_removed),0),max(max_hp),min(100.0*hp/max_hp) from damage_taken d join unit u on u.id=d.source where d.guid=? and d.run_id=? and d.t between ? and ? and coalesce(d.spell,0) in (0,1) and u.entry not in (246404,247301)", (tank, r, x - 4000, y + 1500)).fetchone()
            sc = db.execute('select count(distinct t/300) from damage_taken where instance_id=? and run_id=? and spell=1262253 and t between ? and ?', (i, r, x, y + 4000)).fetchone()[0]
            if sw[0] or held:
                n += 1; bad += sc > 0; heldn += held > 0
                print(f'  {name[-3:]} fury at {round((x-a)/1000):4} s  swings {sw[0]:3}  health lost {100*sw[1]/(sw[2] or 1):4.0f} %  lowest {sw[3] or 0:4.0f} %  plans held {held:3}  screams {sc}')
    print(f'  Furies with another creature on the tank: {n}, tank held in {heldn}, screams in {bad}')
