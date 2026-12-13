"""Per kill: stage lengths and the Intermission timeline from Server.log [3470 t= iN] lines + telemetry damage."""
import re, sys, json, sqlite3, collections
log, db = sys.argv[1], sys.argv[2]
want = set(sys.argv[3].split(',')) if len(sys.argv) > 3 else None
R = re.compile(r'\[3470 t=([\d.]+)s(?: i(\d+))?\] (.*)')
ev = collections.defaultdict(list)
last_inst = None
for line in open(log, errors='replace'):
    m = R.search(line)
    if not m: continue
    t, inst, text = float(m.group(1)), m.group(2), m.group(3)
    ev[inst].append((t, text))
# lines without iN (Echo joins/dies) carry no instance: attach by order to the instance whose time matches
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
encs = {str(r[1]): r for r in c.execute('select id,instance_id,opened_ms,ended_ms,result from encounter where encounter_id=3470')}
rows = []
for inst, lst in sorted(ev.items(), key=lambda x: (x[0] is None, x[0] or '')):
    if inst is None or (want and inst not in want): continue
    g = lambda pat: [t for t, x in lst if re.search(pat, x)]
    cross = (g(r'stage Stage One -> Intermission') or [None])[0]
    s2 = (g(r'stage Intermission -> Stage Two') or [None])[0]
    join = (g(r'casts 1289902 Soul Transfer') or [None])[0]
    tether = (g(r'Ritual of Awakening holds') or [None])[0]
    amani = len(g(r'Gravebound Advance on Restless Amani'))
    waves = [(t, x.split(' - ')[-1]) for t, x in lst if 'casts 1295397 Restless Amani' in x]
    e = encs.get(inst)
    kill = (e[3] - e[2]) / 1000 if e else None
    rows.append(dict(inst=inst, enc=e[0] if e else None, result=e[4] if e else None, kill=kill, cross=cross, join=join, tether=tether, s2=s2, amani=amani, waves=waves))
# Echo deaths: lines without instance ("Echo of Jawae dies") - take from the telemetry target rows instead
for r in rows:
    if r['enc'] is None: continue
    o = c.execute('select opened_ms from encounter where id=?', (r['enc'],)).fetchone()[0]
    deaths = []
    for t, p in c.execute("select t,payload from event where subsystem='Combat' and feature='damage' and type in ('done','white','pet_white') and t>=? and payload like '%263050%' and payload like '%\"killed\":true%' and guid in (select guid from encounter_player where encounter=?) order by t", (o, r['enc'])):
        p = json.loads(p)
        if p.get('target_entry') == 263050 and p.get('killed'): deaths.append(round((t - o) / 1000, 1))
    r['echo_deaths'] = sorted(set(deaths))[:2]
print('inst enc result kill  cross  join   tether  echo1  echo2/S2  inter  E1(from cross) E2win  stage2  amani waves')
for r in rows:
    if r['cross'] is None: continue
    d = r.get('echo_deaths', [])
    e1 = d[0] if d else None
    inter = (r['s2'] - r['cross']) if r['s2'] else None
    s2len = (r['kill'] - r['s2']) if (r['kill'] and r['s2']) else None
    f = lambda v: f"{v:6.1f}" if isinstance(v, (int, float)) else '     -'
    print(f"{r['inst']:>4} {r['enc']!s:>3} {r['result']!s:5} {f(r['kill'])} {f(r['cross'])} {f(r['join'])} {f(r['tether'])} {f(e1)} {f(r['s2'])} {f(inter)} {f(e1 - r['cross'] if e1 else None)} {f(r['s2'] - e1 if (e1 and r['s2']) else None)} {f(s2len)} {r['amani']:4d}  {'; '.join(f'{t:.1f} {w}' for t, w in r['waves'])}")
