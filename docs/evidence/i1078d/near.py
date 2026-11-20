import sqlite3, json, sys, collections, math, bisect
db, run, spawns = sys.argv[1], int(sys.argv[2]), sys.argv[3]
sp = {}
for line in open(spawns):
    f = line.rstrip('\n').split('\t')
    if len(f) >= 12 and f[0].isdigit() and f[11] == '33': sp[int(f[0])] = (float(f[3]), float(f[4]), float(f[5]), int(f[6]), int(f[9]))
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
cls = dict(c.execute("select guid, class from bot")); CL = {1:'warrior',5:'priest',8:'mage',4:'rogue',3:'hunter'}
member = collections.defaultdict(set)
for g, grp in c.execute("select distinct guid, json_extract(payload,'$.group') from event where run_id=? and map=33 and subsystem='Group' and json_extract(payload,'$.group') is not null", (run,)):
    if g: member[grp].add(g)
pos = {}
for grp, gs in member.items():
    for g in gs:
        pos[g] = c.execute("select t, x, y, z from event where run_id=? and guid=? and map=33 and x is not null order by t", (run, g)).fetchall()
pulls = collections.defaultdict(list)
for t, p in c.execute("select t, payload from event where run_id=? and map=33 and feature='pull' and type='pull' and json_extract(payload,'$.result')='pulling' order by t", (run,)):
    d = json.loads(p); pulls[d['group']].append((t, d))
R = float(sys.argv[4]) if len(sys.argv) > 4 else 15
who = collections.Counter(); first_role = collections.Counter(); detail = []
for t, p in c.execute("select t, payload from event where run_id=? and map=33 and feature='pull' and type='kill'", (run,)):
    d = json.loads(p)
    if d.get('in_pack'): continue
    s = sp.get(d.get('spawn_id') or 0)
    if not s or s[3] == 2 or s[4]: continue   # static only
    grp = d['group']; ps = [pt for pt, _ in pulls[grp] if pt <= t]
    if not ps: continue
    t0 = ps[-1]
    best = None
    for g in member[grp]:
        for tt, x, y, z in pos[g]:
            if tt < t0 - 5000 or tt > t: continue
            if math.dist((x, y, z), s[:3]) <= R:
                if best is None or tt < best[0]: best = (tt, g)
                break
    if best:
        first_role[CL.get(cls.get(best[1]), cls.get(best[1]))] += 1
        w = c.execute("select feature||'.'||type||' '||coalesce(json_extract(payload,'$.what'),json_extract(payload,'$.result'),'') from event where run_id=? and guid=? and t<=? and feature in ('spacing','follow','lead','steer','avoid','rotation') and type<>'cast' and type<>'cast_verified' and type<>'cast_unverified' and type<>'cast_refused' order by t desc limit 1", (run, best[1], best[0])).fetchone()
        detail.append((CL.get(cls.get(best[1])), w[0] if w else None))
    else:
        first_role['nobody within %d yd' % R] += 1
print('static out-of-pack kills, first member within', R, 'yd of the spawn point:', dict(first_role))
# what each first-near member was doing at that moment
print(collections.Counter(detail).most_common(14))
