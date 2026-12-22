"""Tactician in the log: Opportunist 456120 appears (or stays while spent) after which cast; the share of Rage casts followed by it, by spell"""
exec(open('ref20.py').read().split("A=float")[0])
import bisect
tot=C.Counter(); got=C.Counter(); op=0; opb=C.Counter(); lastgap=[]
W=[(0,205),(208,395),(505,730),(740,930),(910,1145),(1301,1398)]
RC={12294:'MS',281000:'EX',1269383:'HS',1464:'Slam',845:'Cleave'}
for a,b in W:
    try:
        cs=sorted((r.fs(e['timestamp']),e['abilityGameID']) for e in r.events('Casts','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='cast')
        dm=sorted((r.fs(e['timestamp']),'.456120.' in '.'+(e.get('buffs') or '')) for e in r.events('DamageDone','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='damage' and e.get('buffs'))
    except Exception as x: print(a,b,str(x)[:200]); continue
    ts=[t for t,_ in dm]; bs=[t for t,i in cs if i==446035]
    ops=[t for t,i in cs if i==7384]; op+=len(ops)
    ev=[(t,i) for t,i in cs if i in RC or i==7384]
    for (t,i),(u,j) in zip(ev,ev[1:]):
        inbs=any(0.2<t-x<4.65 for x in bs)
        # the state just before t and between t and the next cast
        k=bisect.bisect_left(ts,t-0.02)-1; pre=dm[k][1] if k>=0 and t-ts[k]<3 else None
        k2=bisect.bisect_left(ts,u-0.02)-1; post=dm[k2][1] if ts[k2]>t+0.05 else None
        if i==7384: opb['opp up' if pre else 'opp down' if pre is False else '?']+=1; continue
        if pre is False and post is not None:
            n=RC[i]+(' in Bladestorm' if inbs and i==12294 else ''); tot[n]+=1; got[n]+=post
    print((a,b),'ok',len(cs))
for k in tot: print(k,tot[k],'opportunist gained',got[k],f"{100*got[k]/tot[k]:.0f} %")
print('all',sum(got.values()),'/',sum(tot.values()),'Overpowers',op,dict(opb))
