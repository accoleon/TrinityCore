#!/usr/bin/env python3
"""calib.py FILE.sqlite...: what `defensive_forecast` expects at a member over 3 and 8 s beside what landed (before absorbs, after its standing reductions), by role, by
the size of the forecast and by whether a boss fights."""
import sqlite3,json,sys,bisect,collections as C,statistics as S
B=C.defaultdict(list)
for f in sys.argv[1:]:
    c=sqlite3.connect(f); H=C.defaultdict(list); role={}
    for g,r in c.execute('select guid,role from keystone_member'): role[g]=r
    boss=C.defaultdict(list)
    for i,a,b in c.execute('select instance_id,begin_ms,end_ms from creature_combat where boss=1 and end_ms is not null'): boss[i].append((a,b))
    dead=C.defaultdict(list)
    for t,g,hr,a,bl,m,k,kl in c.execute('select t,guid,health_removed,absorbed,blocked,max_hp,kind,killed from damage_taken where max_hp>0 order by t'):
        H[g].append((t,100*((hr or 0)+(a or 0)+(bl or 0))/m,k=='melee'))
        if kl: dead[g].append(t)
    T={g:[x[0] for x in v] for g,v in H.items()}
    for t,g,i,p in c.execute("select t,guid,instance_id,payload from event_row where type='defensive_forecast'"):
        if g not in H or any(t<=d<=t+8000 for d in dead[g]): continue
        j=json.loads(p); v=H[g]; a=bisect.bisect_left(T[g],t); l3=l8=s8=0
        while a<len(v) and v[a][0]<t+8000:
            l8+=v[a][1]; s8+=v[a][1] if v[a][2] else 0
            if v[a][0]<t+3000: l3+=v[a][1]
            a+=1
        b=any(x<=t<=y for x,y in boss[i]); B['tank' if role[g]=='tank' else 'other',b].append((j['ahead_pct'],l8,j['ahead_3s_pct'],l3,j['swings_pct']+j['arriving_pct'],s8))
for k,v in sorted(B.items()):
    print(k,len(v),f"8 s expected {S.mean([x[0] for x in v]):.0f} landed {S.mean([x[1] for x in v]):.0f}; 3 s {S.mean([x[2] for x in v]):.0f} / {S.mean([x[3] for x in v]):.0f}; swings 8 s {S.mean([x[4] for x in v]):.0f} / {S.mean([x[5] for x in v]):.0f}")
    for lo,hi in((0,20),(20,40),(40,60),(60,80),(80,100),(100,150),(150,250),(250,9999)):
        w=[x for x in v if lo<=x[0]<hi]
        if len(w)>20: q=sorted(x[1] for x in w); print(f"   expected {lo}-{hi}: {len(w)} landed mean {S.mean(q):.0f} quartiles {q[len(q)//4]:.0f} {S.median(q):.0f} {q[3*len(q)//4]:.0f}; its other part {S.mean([x[0]-x[4] for x in w]):.0f} / {S.mean([x[1]-x[5] for x in w]):.0f}")
