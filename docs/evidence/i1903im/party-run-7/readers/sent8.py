import sys, sqlite3, json
G = {}
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); R = int(sys.argv[2])
for i, o, z, res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and name='Sentinel of Winter' order by opened_ms", (R,)):
    who = dict(c.execute("select guid,name from encounter_player where encounter=?", (i,))); q = ','.join(map(str, who))
    seen = {}; 
    for t, p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='damage' and type='taken' and t between ? and ? order by t", (R, o, z or o+600000)):
        d = json.loads(p)
        if d.get('spell') == 1235829: seen.setdefault(d.get('source_guid'), round((t - o) / 1000)); G.setdefault((next(iter(who.values()))[-2:], d.get('source_guid')), []).append(i)
    print(next(iter(who.values()))[-2:], res, 'Shivercores that struck (first hit s):', sorted(seen.values()))
r = {k for k, v in G.items() if len(set(v)) > 1}; print('Shivercores striking in more than one pull of a party:', len(r), 'of', len(G))
