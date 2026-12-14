import json
d=json.load(open('/tmp/i1716dr4ref/reap.json'))
ev=[e for e in d['kills'][0]['events'] if e['source']=='DemonHunter-Devourer#197']
casts=[e['t_s'] for e in ev if e['type']=='cast' and e['ability']==1226019]
dmg=[e for e in ev if e['type']=='damage' and e['ability']==1225823]
souls=[e['t_s'] for e in ev if e['ability']==1223628 and e['type']=='resourcechange']
crav=[e['t_s'] for e in ev if e['ability']==1238495 and e['type']=='applybuff']
for i,c in enumerate(casts):
    nxt=[x for x in dmg if x['t_s']>=c and x['t_s']<c+1.5]
    # souls consumed from cast-0.05 to damage time
    end = nxt[0]['t_s'] if nxt else c+1.0
    n=sum(1 for s in souls if c-0.05<=s<=end+0.05)
    cr=any(c-12<=x<=c for x in crav)
    print(f"{c:6.1f} souls {n:2d} craving_recent {int(cr)} dmg {nxt[0]['amount'] if nxt else '-'} {nxt[0].get('hitType','') if nxt else ''}")
print(dmg[0])
