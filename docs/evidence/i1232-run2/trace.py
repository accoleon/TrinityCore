"""Item 1232: trace the link=none patrol/wander adds of engaged pulls: trace.py <window> <nodes.tsv> <creatures.tsv> <t0>."""
import sqlite3, sys, json, math, collections
W, NODES, CRE, T0 = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
c = sqlite3.connect('file:' + W + '?mode=ro', uri=True)
nodes = collections.defaultdict(list)
for i, l in enumerate(open(NODES)):
    if i == 0: continue
    f = l.split('\t'); nodes[int(f[0])].append((float(f[2]), float(f[3]), float(f[4])))
cre = {}
for i, l in enumerate(open(CRE)):
    if i == 0: continue
    f = l.rstrip('\n').split('\t')
    cre[int(f[0])] = dict(x=float(f[2]), y=float(f[3]), z=float(f[4]), mt=int(f[5]), wd=float(f[6]), leader=int(f[7]), lmt=int(f[8]), path=int(f[9]))
def pathof(sp):
    s = cre[sp]
    if s['mt'] == 2 and s['path']: return s['path']
    if s['leader'] and cre.get(s['leader'], {}).get('path'): return cre[s['leader']]['path']
    return 0
def segdist(path, x, y, z):
    best = (1e9, None)
    P = nodes[path]
    for i in range(len(P)):
        a = P[i]; b = P[i + 1 if i + 1 < len(P) else i]
        dx, dy = b[0] - a[0], b[1] - a[1]; L = dx * dx + dy * dy
        t = max(0, min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / L)) if L > 0 else 0
        px, py, pz = a[0] + t * dx, a[1] + t * dy, a[2] + t * (b[2] - a[2])
        d = math.hypot(px - x, py - y)
        if d < best[0]: best = (d, (round(px,1), round(py,1), round(pz,1)), i)
    return best
names = dict(c.execute("select guid,name from bot"))
J = lambda p, k: json.loads(p).get(k)
pulls = {}
for i, t, pl in c.execute("select id,t,payload from event where feature='pull' and type='pull' and json_extract(payload,'$.result')='pulling'"):
    p = json.loads(pl); pulls[(p['group'], p['pull_n'])] = (i, t, p)
# members per group: guids appearing on pull/spacing rows with that group
members = collections.defaultdict(set)
for g, guid in c.execute("select distinct json_extract(payload,'$.group'), guid from event where json_extract(payload,'$.group') like 'Party-%' and guid is not null"):
    members[g].add(guid)
adds = c.execute("select id,t,guid,payload from event where feature='pull' and type='add' and json_extract(payload,'$.link')='none' order by t").fetchall()
for aid, at, aguid, pl in adds:
    a = json.loads(pl)
    pr = pulls.get((a['group'], a['pull_n']))
    if not pr or pr[2]['picker'] != 'engaged': continue
    sp = a['spawn_id']; s = cre[sp]; path = pathof(sp)
    kind = 'patrol' if path else ('wander' if s['mt'] == 1 else 'still')
    pid, pt, pp = pr
    hs = c.execute("select id,payload from event where feature='pull' and type='hold_spot' and json_extract(payload,'$.group')=? and json_extract(payload,'$.pull_n')=? and json_extract(payload,'$.result') in ('clear','none_clear') and id>=?", (a['group'], a['pull_n'], pid)).fetchone()
    h = json.loads(hs[1]) if hs else None
    print("== add %d +%.1fs party %s pull %d %s spawn %d %s path %d victim %s add_at (%.1f,%.1f) tank_yd %.1f" % (aid, (at - T0) / 1e3, a['group'][-1], a['pull_n'], a['name'], sp, kind, path, a.get('victim'), a['x'], a['y'], a['tank_yd']))
    print("   pull %d +%.1fs picker engaged head %s pack %s (add %.1fs after the pull)" % (pid, (pt - T0) / 1e3, pp['name'], pp['pack_spawns'], (at - pt) / 1e3))
    # prior pulls this spawn was in
    prior = [(k[1], v[2]['picker'], v[0]) for k, v in pulls.items() if k[0] == a['group'] and k[1] < a['pull_n'] and str(sp) in v[2].get('pack_spawns', '').split(',')]
    pf = c.execute("select id, json_extract(payload,'$.pull_n') from event where feature='pull' and type='patrol_first' and json_extract(payload,'$.group')=? and json_extract(payload,'$.spawn_id')=?", (a['group'], sp)).fetchall()
    gu = c.execute("select id, json_extract(payload,'$.pull_n'), json_extract(payload,'$.why'), json_extract(payload,'$.seconds') from event where feature='pull' and type='pull' and json_extract(payload,'$.result')='gave_up' and json_extract(payload,'$.group')=? and t<=?", (a['group'], at)).fetchall()
    print("   spawn in earlier pull packs: %s; patrol_first rows on it: %s" % (prior, pf))
    if h:
        sx, sy, sz = h['spot_x'], h['spot_y'], h['spot_z']
        if path:
            d, pt3, seg = segdist(path, sx, sy, sz)
            print("   hold_spot %d (%.1f,%.1f,%.1f) %s nearest %s %s margin %.1f; path nearest point %s seg %d: %.1f yd 2D from spot, dz %.1f" % (hs[0], sx, sy, sz, h['result'], h.get('nearest_name'), h.get('nearest_spawn'), h.get('margin_yd', 0), pt3, seg, d, pt3[2] - sz))
        else:
            ld = s if not s['leader'] else cre[s['leader']]
            print("   hold_spot %d (%.1f,%.1f,%.1f) %s nearest %s %s margin %.1f; wander home %.1f yd from spot (wander %.0f), dz %.1f" % (hs[0], sx, sy, sz, h['result'], h.get('nearest_name'), h.get('nearest_spawn'), h.get('margin_yd', 0), math.hypot(s['x'] - sx, s['y'] - sy), s['wd'], s['z'] - sz))
        # spot moves between pull and add
        mv = c.execute("select id, round((t-?)/1000.0,1), json_extract(payload,'$.result'), round(json_extract(payload,'$.spot_yd'),1), round(json_extract(payload,'$.tank_yd'),1) from event where feature='pull' and type='hold_spot' and json_extract(payload,'$.group')=? and json_extract(payload,'$.pull_n')=? and id>? and t<=?", (T0, a['group'], a['pull_n'], hs[0], at)).fetchall()
        print("   hold_spot rows after: %s" % mv)
        for g in sorted(members[a['group']]):
            r = c.execute("select id,t,x,y,z,feature,type from event where guid=? and t<=? and t>=? and x is not null order by t desc limit 1", (g, at, at - 3000)).fetchone()
            if not r: print("     %-10s no row in 3 s" % names.get(g)); continue
            dsp = math.hypot(r[2] - sx, r[3] - sy)
            dpath = segdist(path, r[2], r[3], r[4])[0] if path else math.hypot(r[2] - s['x'], r[3] - s['y']) - s['wd']
            mvs = c.execute("select feature||'.'||type||coalesce(':'||json_extract(payload,'$.what'),'')||coalesce(':'||json_extract(payload,'$.result'),''), count(*) from event where guid=? and t between ? and ? and (feature in ('follow','spacing','steer') or (feature='pull' and type in ('move_refused','hold_spot'))) group by 1 order by 2 desc limit 4", (g, at - 8000, at)).fetchall()
            print("     %-10s ev %d at (%.1f,%.1f,%.1f) %.1f yd from spot, %.1f yd from path/area; moves 8 s before: %s" % (names.get(g), r[0], r[2], r[3], r[4], dsp, dpath, mvs))
