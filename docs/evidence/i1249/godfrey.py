import sqlite3, json, sys
for path in sys.argv[1:]:
    db = sqlite3.connect(path); ent = {}; out = []
    for t, ty, p in db.execute("select t,type,payload from event where subsystem='Group' and ((feature='run' and type='enter') or (feature='pull' and type='kill')) order by t"):
        p = json.loads(p); g = p.get('group')
        if ty == 'enter': ent.setdefault(g, t)
        elif p.get('name') == 'Lord Godfrey' and g in ent: out.append((g[-2:], round((t-ent[g])/60000, 1)))
    v = [m for _, m in out]; print(path.split('/')[-1], out, 'mean', round(sum(v)/len(v), 2) if v else None)
