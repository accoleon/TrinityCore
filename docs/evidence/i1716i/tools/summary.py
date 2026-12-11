"""One line per pull, the same for the earlier run's pulls and this run's: kill time, deaths, the healers' stand walk
idle (idle.py's stand_walk), the healers' stand walks (count, summed and longest yards), each caster's idle (the pull's
length less its active time from encounter_player) and its threat hold seconds (from each hold_* threat_hold line to
the next threat_hold line or cast of that bot).

usage: summary.py <bots-events.sqlite> <idle.json dir> <label> <encounter>:<pull file number>...
"""
import json
import sqlite3
import sys

db = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
d, label = sys.argv[2], sys.argv[3]
CASTERS = {'Mage-Arcane': 'Arcane', 'Druid-Balance': 'Balance', 'Evoker-Devastation': 'Devastation'}
for arg in sys.argv[4:]:
    enc, n = arg.split(':')
    enc = int(enc)
    opened, ended = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
    dur = (ended - opened) / 1000.0
    idle = json.load(open(f'{d}/pull{n}-idle.json'))
    healers = [b['name'] for b in idle['bots'] if b['kind'] == 'healer']
    sw = sum(b['idle']['stand_walk'] for b in idle['bots'] if b['kind'] == 'healer')
    deaths = db.execute("select sum(deaths) from encounter_player where encounter=?", (enc,)).fetchone()[0]
    walks = []
    for name in healers:
        g = db.execute("select guid from encounter_player where encounter=? and name=?", (enc, name)).fetchone()[0]
        walks += [json.loads(p).get('dest_yd', 0) for (p,) in db.execute(
            "select payload from event where guid=? and type='stand_walk' and t between ? and ?", (g, opened, ended))]
    casters = []
    for g, name, spec, active in db.execute("select guid, name, spec, active_ms from encounter_player where encounter=?", (enc,)):
        pass
    rows = db.execute("select p.guid, p.name, p.active_ms, (select payload from event e where e.guid=p.guid and e.type='stand' "
                      "and e.t between ? and ? limit 1) from encounter_player p where p.encounter=?", (opened, ended, enc)).fetchall()
    out = []
    for g, name, active, _ in rows:
        spec = next((s for s in CASTERS if s.split('-')[1].lower() in json.dumps(
            db.execute("select payload from event where guid=? and type='stats' and t between ? and ? limit 1",
                       (g, opened - 5000, ended)).fetchone() or '').lower()), None)
        holds = db.execute("select t, json_extract(payload,'$.what') from event where guid=? and type='threat_hold' and t between ? and ? "
                           "order by t", (g, opened, ended)).fetchall()
        casts = [t for (t,) in db.execute("select t from event where guid=? and type in ('cast_verified','cast_unverified') "
                                          "and t between ? and ? order by t", (g, opened, ended))]
        held = 0.0
        for (t0, w0), (t1, w1) in zip(holds, holds[1:] + [(ended, '')]):
            if str(w0).startswith('hold'):
                t1 = min([t1] + [t for t in casts if t > t0][:1])
                held += (t1 - t0) / 1000.0
        out.append((name, active / 1000.0, held))
    byname = {name: (a, h) for name, a, h in out}
    cs = []
    for b in idle['bots']:
        if b['kind'] != 'ranged':
            continue
        for key, short in (('Kriadrar', 'Arcane'), ('Thaethars', 'Balance'), ('Zelkakorth', 'Devastation')):
            if b['name'].startswith(key):
                a, h = byname[b['name']]
                cs.append(f"{short} idle {dur - a:5.1f} s (threat hold {h:4.1f})")
    print(f"{label} pull {n} (enc {enc}): kill {dur:.1f} s, deaths {deaths}; healer stand_walk idle {sw:5.1f} s, healer stand walks "
          f"{len(walks)} / {sum(walks):.0f} yd / longest {max(walks or [0]):.0f} yd; " + ', '.join(cs))
