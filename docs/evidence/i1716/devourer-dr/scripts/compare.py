#!/usr/bin/env python3
"""One bot's Devourer pull against Zalam (Qd8PDF6ZC7MtLWXG#22): casts per ability (bot event log, cast_verified) and
damage per ability (the slice's encounter_spell rows) beside Zalam's (zalam-cast-events.json, zalam-damage-events.json,
read from wcl-ref events), plus Void Metamorphosis windows (Server.log enter/leave lines are counted by the caller).
usage: compare.py <bots-events.sqlite> <encounter id> <bot name>"""
import collections, json, os, sqlite3, sys
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAST = {473662: 'Consume', 1217610: 'Devour', 473728: 'Void Ray', 1221150: 'Collapsing Star', 1226019: 'Reap',
        1245453: 'Cull', 1245470: "Reaper's Toll", 1245412: 'Voidblade', 1245483: 'Pierce the Veil', 1246167: 'The Hunt',
        1259431: "Predator's Wake", 198793: 'Vengeful Retreat', 1241937: 'Soul Immolation', 258920: 'Soul Immolation'}
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
enc, name = int(sys.argv[2]), sys.argv[3]
opened, ended = db.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
dur = (ended - opened) / 1000
guid = db.execute('select guid from bot where name=?', (name,)).fetchone()[0]
ours_c = collections.Counter()
for (p,) in db.execute("select payload from event where guid=? and subsystem='Combat' and feature='rotation' and type='cast_verified' "
                       "and t between ? and ?", (guid, opened, ended)):
    sid = json.loads(p).get('spell')
    if sid in CAST:
        ours_c[CAST[sid]] += 1
# Zalam's casts: the Warcraft Logs Casts table stored in the reference (cast_counts of actor 295)
REF = os.path.join(HERE, '..', '..', '..', 'reference', 'wcl', '3470-raid-finder-nekzali-Qd8PDF6ZC7MtLWXG-22.json')
if not os.path.exists(REF):
    REF = os.path.join(os.environ.get('ROOT', '/home/accoleon/wowmidnight'), 'docs/reference/wcl/3470-raid-finder-nekzali-Qd8PDF6ZC7MtLWXG-22.json')
zalam = [p for p in json.load(open(REF))['players'] if p['actor_id'] == 295][0]
ref_c = collections.Counter({CAST[int(k)]: v['n'] for k, v in zalam['cast_counts'].items() if int(k) in CAST})
ref = json.load(open(os.path.join(HERE, 'zalam-damage-events.json')))
ref_d = collections.defaultdict(lambda: [0, 0])
for e in ref['events']:
    r = ref_d[e['ability']]; r[0] += (e['amount'] or 0) + (e['absorbed'] or 0); r[1] += 1
ours_d = {}
cols = [r[1] for r in db.execute('pragma table_info(encounter_spell)')]
for row in db.execute('select * from encounter_spell where encounter=? and guid=?', (enc, guid)):
    r = dict(zip(cols, row))
    if r.get('kind', 'damage') != 'damage':
        continue
    a = ours_d.setdefault(r['spell'], [0, 0]); a[0] += r['amount'] + r.get('absorbed', 0); a[1] += r['hits']
names = {e['ability']: e['ability_name'] for e in ref['events']}
print(f'{name} encounter {enc}: {dur:.1f} s; Zalam 192.0 s')
print('%-20s %6s %6s' % ('casts', 'ours', 'Zalam'))
for k in sorted(set(ours_c) | set(ref_c), key=lambda k: -ref_c[k]):
    print('%-20s %6d %6d' % (k, ours_c[k], ref_c[k]))
tot_o = sum(v[0] for v in ours_d.values()); tot_r = sum(v[0] for v in ref_d.values())
print('%-34s %8s %8s %6s %6s %8s %8s %6s' % ('damage', 'k/s', 'ref k/s', 'hits', 'ref', 'per hit', 'ref', 'ratio'))
for sid in sorted(set(ours_d) | set(ref_d), key=lambda s: -ref_d[s][0] if s in ref_d else -ours_d[s][0]):
    o = ours_d.get(sid, [0, 0]); r = ref_d.get(sid, [0, 0])
    oph = o[0] / o[1] if o[1] else 0; rph = r[0] / r[1] if r[1] else 0
    print('%-34s %8.1f %8.1f %6d %6d %8.0f %8.0f %6s' % (f'{sid} {names.get(sid, "")[:24]}', o[0] / dur / 1e3, r[0] / 191.995 / 1e3,
          o[1], r[1], oph, rph, ('%.2f' % (o[0] / dur / (r[0] / 191.995))) if r[0] else '-'))
print('%-34s %8.1f %8.1f   ratio %.2f (listed abilities)' % ('total', tot_o / dur / 1e3, tot_r / 191.995 / 1e3, (tot_o / dur) / (tot_r / 191.995)))
