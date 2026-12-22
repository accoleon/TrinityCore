"""At each wind start: whether the tank is sheltered, by whether its stand lane ran (a pull.stand_pack row of the tank within 2 s before)."""
exec(open(__import__('pathlib').Path(__file__).parent/'shel.py').read().split("S=C.Counter()")[0])
S=C.Counter()
for t,g,d,x,y in H:
    if not d['tank']: continue
    rows=[json.loads(p) for (p,) in c.execute("select payload from event where guid=? and t between ? and ? and feature='pull' and type='stand_pack'",(g,t-2000,t+500))]
    S['lane' if any(r.get('gate') not in('chain_over','no_window','') for r in rows) else 'no lane','sheltered' if d.get('sheltered') else 'outside']+=1
for k,v in sorted(S.items()): print(v,k)
