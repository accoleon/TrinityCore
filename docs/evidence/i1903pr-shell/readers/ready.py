#!/usr/bin/env python3
"""ready.py DB RUN: each death: the own defensives that had their cooldown back (by the last time the bot's aura of it began and the shortest time between two of its
presses in the archive), whether the rule had a forecast in the 4 s before, what it last held and why."""
import collections, json, sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); run = int(sys.argv[2])
OWN = {104: {22812: 'Barkskin', 61336: 'Survival Instincts', 102558: 'Incarnation'}, 250: {48792: 'Icebound Fortitude', 55233: 'Vampiric Blood', 48707: 'Anti-Magic Shell', 49028: 'Dancing Rune Weapon'},
       268: {115203: 'Fortifying Brew', 120954: 'Fortifying Brew', 1241059: 'Celestial Infusion', 322507: 'Celestial Infusion', 132578: 'Niuzao'}, 257: {19236: 'Desperate Prayer', 586: 'Fade'}, 65: {498: 'Divine Protection', 642: 'Divine Shield'},
       264: {108271: 'Astral Shift'}, 262: {108271: 'Astral Shift'}, 263: {108271: 'Astral Shift'}, 71: {118038: 'Die by the Sword', 97463: 'Rallying Cry', 23920: 'Spell Reflection'}, 62: {235450: 'Prismatic Barrier', 414658: 'Ice Cold', 342246: 'Alter Time'},
       261: {1966: 'Feint', 5277: 'Evasion', 31224: 'Cloak of Shadows', 185311: 'Crimson Vial'}, 266: {104773: 'Unending Resolve', 108416: 'Dark Pact'}}
CD = {22812: 34, 61336: 90, 102558: 90, 48792: 120, 55233: 60, 48707: 40, 49028: 60, 115203: 120, 120954: 120, 1241059: 60, 322507: 60, 132578: 120, 19236: 70, 586: 20, 498: 42, 642: 210, 108271: 90, 118038: 85, 97463: 180, 23920: 20,
      235450: 25, 414658: 180, 342246: 50, 1966: 15, 5277: 120, 31224: 120, 185311: 30, 104773: 135, 108416: 45}
tally = collections.Counter(); n = 0
for kid, inst, start, route in db.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id', (run,)).fetchall():
    for g, spec in db.execute('select guid,spec from keystone_member where keystone_run=?', (kid,)).fetchall():
        for t, spell, src, taken in db.execute('select t,spell,(select name from unit where id=source),100*(health_removed+overkill)/max_hp from damage_taken where run_id=? and guid=? and killed=1 and t>=?', (run, g, start)).fetchall():
            n += 1; ready = []
            for s, name in OWN.get(spec, {}).items():
                last, = db.execute('select max(t) from member_aura where run_id=? and guid=? and what=0 and spell=? and t<=?', (run, g, s, t)).fetchone()
                if last and (t - last) / 1000 >= CD[s]: ready.append(name)
            view = db.execute("select count(*) from event_row where run_id=? and guid=? and type='defensive_forecast' and t between ? and ?", (run, g, t - 4000, t)).fetchone()[0]
            h = db.execute("select t,payload from event_row where run_id=? and guid=? and type='defensive_hold' and t<=? order by t desc limit 1", (run, g, t)).fetchone(); j = json.loads(h[1]) if h else {}
            for x in ready: tally[x] += 1
            print(f"{route} i{inst} spec {spec} {(t - start) / 1000:.0f} s {src} {spell} {taken}% | ready {ready} | forecast {view} | last hold {j.get('held') or '-'} {j.get('why')} open {j.get('open')} {(t - h[0]) / 1000 if h else '-'} s before")
print('deaths', n, 'ready at a death', dict(tally))
