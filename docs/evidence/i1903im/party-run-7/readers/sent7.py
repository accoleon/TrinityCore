import sys, sqlite3, json, collections as C
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2]); n = dict(c.execute("select guid,name from bot"))
dt = C.Counter(); first = C.Counter()
for i, o, z, res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and name='Sentinel of Winter' order by opened_ms", (R,)):
    who = dict(c.execute("select guid,name from encounter_player where encounter=?", (i,))); q = ','.join(map(str, who)); v = []
    for t, g, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in ({q}) and feature='death' and type='died' and t between ? and ?", (R, o, (z or o + 600000) + 3000)):
        d = json.loads(p)
        last = c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t<=? order by t desc limit 1", (R, g, t)).fetchone()
        sp = json.loads(last[0]).get('spell') if last else None
        v.append((round((t - o) / 1000), n[g][:4], d.get('killer_name'), sp)); dt[d.get('killer_name'), sp] += 1
    if v: first[v[0][2], v[0][3]] += 1
    print(next(iter(who.values()))[-2:], res, round(((z or o) - o) / 1000), 's', v)
print('deaths by killer, last spell:', dt.most_common())
print('first death of a pull:', first.most_common())
