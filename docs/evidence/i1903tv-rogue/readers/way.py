"""way.py DB LABEL T0 [LO HI]: each second, the tank's place, the Rogue's distance to it, its victim and that creature's distance to the tank, the rogue's target order and owner."""
from ourrogue import *
db,lab,t0=sys.argv[1],sys.argv[2],float(sys.argv[3]);lo,hi=(float(sys.argv[4]),float(sys.argv[5])) if len(sys.argv)>4 else(-6,14)
S=next(s for s in oload(db) if s['run']==lab);d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0];U={i:(e,n,g) for i,e,n,g in d.execute('select id,entry,name,guid from unit')};s0=S['start']
cs=C.defaultdict(list)
for t,u,x,y in d.execute('select t,unit,x,y from creature_sample where run_id=? and instance_id=? and t between ? and ?',(rn,S['inst'],s0+(t0+lo-3)*1000,s0+(t0+hi+3)*1000)): cs[u].append(((t-s0)/1000,x/100,y/100))
ms=d.execute('select t,target,flags,spell,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,S['g'],s0+(t0+lo)*1000,s0+(t0+hi)*1000)).fetchall()
last=None
for t,tg,fl,sp,x,y in ms:
    q=(t-s0)/1000
    if last and q-last<.9: continue
    last=q;T_=near(S['pos'][S['tank']],q);dd=lambda a:round(math.dist(a[1:],T_[1:])) if a and T_ else None
    v=near(cs.get(tg,[]),q);al=[dd(near(l,q)) for u,l in cs.items() if any(z[2]==u and abs(z[0]-q)<8 for z in S['dmg'])]
    ords=[p.get('kind')+':'+(p.get('role') or p.get('step') or '')+':'+str(p.get('target') or '')[:18]+(f"({p.get('need')})" if p.get('need') else '') for tt,f,ty,p in S['ev'] if ty=='order' and p.get('state')=='issued' and q-1<tt<=q and p['kind'] not in('burst','guard','defensive')]
    as_=[(p.get('what')+':'+str(p.get('target'))[:14]+':'+p.get('reason','')[:70]) for tt,f,ty,p in S['ev'] if ty=='assist' and q-1<tt<=q]
    print(f"{q-t0:5.1f} rogue-tank {dd((q,x/100,y/100))} victim {U.get(tg,(0,'-'))[1][:20]} its tank yd {dd(v)} its rogue yd {round(math.dist(v[1:],(x/100,y/100))) if v else None} creatures at tank {sum(a is not None and a<=8 for a in al)}/{len(al)}",ords,as_)
