# the Feral's own projections during volleys 3 and 5: does the Bear Form row see the throws, is Frenzied Regeneration ready
from lib import *
for db in('r10.sqlite','r11.sqlite'):
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        T0=[g for g,x in nm.items() if x[0].startswith('Tufl')][0]
        th=[(t,d) for t,g,ty,d in ev(c,R,nm,a,b,"feature='damage' and type='taken'") if g==T0 and d['spell']==1234734]
        fr=[t for t,g,ty,d in ev(c,R,nm,a-40000,b,"(feature='rotation' and type in('cast_verified','cast_unverified'))") if g==T0 and d.get('spell')==22842]
        for v in(2,4):
            t0=a+30300+40100*v
            w=[(round((t-t0)/1000,1),round(100*d['health_removed']/d['max_hp']),round(100*d['hp']/d['max_hp'])) for t,d in th if t0<=t<=t0+8000]
            if len(w)<2: continue
            P=[]
            for t,g,ty,d in ev(c,R,nm,t0-500,t0+6500,"feature='heal' and type='projection'"):
                if d['member']==nm[T0][0]: P.append((round((t-t0)/1000,1),round(d['now_pct']),round(d['projected_pct']),round(d['due_pct']),round(d['random_hit_pct']),round(d['cast_pct'])))
            last=[x for x in fr if x<t0]
            print(db[:3],nm[T0][0][-2:],'volley',v+1,'throws (s, loss %, health after)',w,'| FR cast s before',round((t0-last[-1])/1000) if last else None,'| projections (s, now, projected, due, random, cast)',sorted(set(P))[:12])
