import sqlite3, sys, json, math, re
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
stalls_txt = open(sys.argv[2]).read()
for block in stalls_txt.split('== ')[1:]:
    g = block.split()[0]
    if not g.startswith('Party'): continue
    E = c.execute("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?", (g,)).fetchone()[0]
    m = re.search(r"stalls >15 s \(no damage, no heal\) \d+: (\[.*\])", block)
    for name, cls, start, dur in eval(m.group(1)):
        guid = c.execute("select guid from bot where name=?", (name,)).fetchone()[0]
        a, b = E + int(start*1000), E + int((start+dur)*1000)
        rows = c.execute("select t, z, payload from event where guid=? and feature='spacing' and type='posture' and t between ? and ? order by t", (guid, a, b)).fetchall()
        last3d = None; out = []
        for t, z, p in rows:
            p = json.loads(p)
            if p.get('what') == 'melee': last3d = p.get('distance')
            elif p.get('what') in ('geometry',) and last3d is not None and 'target_x' in p:
                d2 = math.hypot(p['x']-p['target_x'], p['y']-p['target_y'])
                out.append((round((t-E)/1000,1), round(d2,1), round(last3d,1)))
                last3d = None
        ref = c.execute("select count(*) from event where t between ? and ? and feature='pull' and type in ('move_refused','open_refused') and guid=?", (a, b, guid)).fetchone()[0]
        print(g[-2:], name, cls, start, dur, 'refusal_rows', ref, 'd2/d3:', out[:6])
