# per Avatar of Determination fight: gather start, leg order, tag, stand, the first Glacial Tombs, each member's distance to the tank at the
# gather's start, the tag, the stand, the tombs and 8 s after them, seconds after the tag until two damage dealers are within 10 yd; Pulverize on the tank.
import sys
from common import *
rows=[]
for P in parties():
    pos=collections.defaultdict(list)
    for t,g,x,y in P.c.execute(f"select t,guid,x,y from event where run_id=? and guid in({P.q}) and t between ? and ? and x is not null order by t",(P.run,P.o,P.e)): pos[g].append((t,x,y))
    def at(g,t):
        a=pos[g]; i=bisect.bisect(a,(t,1e9,0))-1; return a[i][1:] if i>=0 else None
    def yd(t):
        c=at(P.tank,t); return {P.names[g][:4]:round(((at(g,t)[0]-c[0])**2+(at(g,t)[1]-c[1])**2)**.5) for g in P.m if g!=P.tank and at(g,t) and c}
    eng=[r for r in P.ev("feature='pull' and type='engaged'") if r[5]['entry']==241869]; seen=set()
    tk=P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1241464"); pv=[r[0] for r in P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280") if r[1]==P.tank]
    died=[r[0] for r in P.ev("feature='death' and type='died'") if r[1]==P.tank]
    ch=P.ev("feature='pull' and type='chain'")
    for r in eng:
        if r[5]['guid'] in seen: continue
        seen.add(r[5]['guid']); tg=r[0]
        b=[c for c in ch if c[5]['result']=='begin' and tg-60000<c[0]<=tg+500]; b=b[-1] if b else None
        first=[k[0]-2000 for k in tk if tg<k[0]<tg+30000]; tomb=first[0] if first else None
        S=lambda t:f"{(t-tg)/1000:+.1f}"
        st=[c for c in ch if c[5]['result'] in('stand','stand_at','collapse_begin') and tg-1000<c[0]<tg+40000]
        near=None
        for s in range(0,40):
            q=[v for k,v in yd(tg+s*1000).items() if k!='Kuko']
            if sum(v<=10 for v in q)>=2: near=s; break
        hit=tomb and any(0<p-tomb<11000 for p in pv); dead=[d for d in died if tg<d<tg+40000]
        e=dict(party=P.suf,tag=tg,start=b and (b[0]-tg)/1000,tomb=tomb and (tomb-tg)/1000,near=near,hit=bool(hit),dead=bool(dead),q=yd(tomb) if tomb else {},spawn=r[5]['spawn_id'])
        rows.append(e)
        print(f"{P.suf} spawn {r[5]['spawn_id']} tag {(tg-P.o)/1000:.0f} s, gather begin {S(b[0]) if b else None}, stand {S(st[0][0]) if st else None}, tombs {S(tomb) if tomb else None}, two dealers within 10 yd after {near} s{', PULVERIZE ON TANK' if hit else ''}{', TANK DEAD '+S(dead[0]) if dead else ''}")
        print('    yd at start',yd(b[0]) if b else None,'tag',yd(tg),'tombs',yd(tomb) if tomb else None,'+4',yd(tomb+4000) if tomb else None,'+8',yd(tomb+8000) if tomb else None)
        if b:
            seq=[c for c in P.ev("feature='pull' and type='engaged'",b[0],tg+15000)]
            print('    drawn',' '.join(f"{(c[0]-b[0])/1000:.0f}:{c[5]['name'].split()[-1]}" for c in seq))
A=[r for r in rows if r['tomb']]
def ds(r): return sorted(v for k,v in r['q'].items() if k!='Kuko')
far=[r for r in A if ds(r) and ds(r)[0]>10]
print(len(A),'fights with tombs; no dealer within 10 yd at the first tombs:',len(far),'tank hit',sum(r['hit'] for r in far),'dead',sum(r['dead'] for r in far),'| else',len(A)-len(far),'hit',sum(r['hit'] for r in A if r not in far),'dead',sum(r['dead'] for r in A if r not in far))
for k in('start','tomb','near'):
    v=sorted(abs(r[k]) for r in A if r[k] is not None); print(k,'n',len(v),'median',v[len(v)//2],'min',v[0],'max',v[-1]) if v else None
