"""Razor Dive in a stretch of a key: dive.py ARCHIVE.sqlite FROM TO KEY...
The members that bleed at once, their health, the heals that reach them and what the healer casts."""
import sqlite3, json, sys, subprocess, re, collections as C
N = {264: 'RSham', 62: 'Arcane', 261: 'Sub', 104: 'Guard', 71: 'Arms'}
db, a, b, keys = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), sys.argv[4:]
d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); d.text_factory = lambda x: x.decode('utf8', 'replace')
nm = {}
def name(i):
    if i not in nm:
        o = subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2', 'get', 'SpellName', '--id', str(i)], capture_output=True, text=True).stdout
        m = re.search(r'Name\S*\s+(.+)', o); nm[i] = (m[1].strip() if m else '') + f' {i}'
    return nm[i]
for k in keys:
    rn, i, s0 = d.execute('select run_id,instance_id,started_ms from keystone_run where id=?', (k,)).fetchone()
    M = {g: N[s] for g, s in d.execute('select guid,spec from keystone_member where keystone_run=?', (k,))}
    A, B = s0 + a * 1000, s0 + b * 1000
    print('== key', k)
    for g, n in M.items():
        tk = [t for t, in d.execute('select t from damage_taken where run_id=? and guid=? and spell=1238439 and t between ? and ? order by t', (rn, g, A, B))]
        sp = []
        for t in tk:
            if sp and t - sp[-1][1] < 1600: sp[-1][1] = t
            else: sp.append([t, t])
        hp = d.execute('select t,hp*100/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t', (rn, g, A, B)).fetchall()
        heal = d.execute('select spell,sum(effective),count(*) from heal_done h where run_id=? and target in(select id from unit where low=? or id=?) and t between ? and ? group by spell order by 2 desc limit 6', (rn, g, g, A, B)).fetchall()
        print('  ', n, 'bleeds', [(round((x - s0) / 1000, 1), round((y - s0) / 1000, 1)) for x, y in sp], 'lowest', min(((h, round((t - s0) / 1000, 1)) for t, h in hp), default=None), 'healed by', [(name(s), round((e or 0) / 1e3), c) for s, e, c in heal])
    for t, g, ty, p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and t between ? and ? order by t", (rn, i, A, B)):
        j = json.loads(p)
        if M.get(g) == 'RSham': print('      heal', round((t - s0) / 1000, 1), name(j['spell']), j.get('target_name') or j.get('target') or '')
