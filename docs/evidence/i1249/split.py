import sqlite3, json, sys, collections
db = sqlite3.connect(sys.argv[1]); keep = set(sys.argv[2].split(','))
ro = collections.Counter(); st = collections.Counter(); pw = collections.Counter(); pwn = collections.Counter()
for t, ty, p in db.execute("select t, type, payload from event where type in ('move_refused','patrol_wait')"):
    p = json.loads(p); g = p.get('group', '')[-2:]
    if g not in keep: continue
    if ty == 'patrol_wait':
        if p.get('result') != 'begin': pw[g] += p.get('wait_ms', 0) or 0; pwn[(g, p['result'])] += 1
        continue
    if p.get('kind') != 'chase' or 'nearest_yd' not in p: continue
    sm = p['nearest_yd'] - p['nearest_aggro_yd'] - 5 - p['extra_yd']
    (ro if abs(sm - p['margin_yd']) > 0.05 and sm >= 0 else st)[g] += p['refused']
for g in sorted(keep): print(g, 'roam_only', ro[g], 'static_or_both', st[g], 'patrol_wait_s', round(pw[g]/1000))
print('sum roam_only', sum(ro.values()), 'rest', sum(st.values()), 'patrol_wait_s', round(sum(pw.values())/1000))
