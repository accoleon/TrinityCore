"""Gaps of more than G seconds between presses of one spec at 4+ creatures: what the member did. gaps.py DB KEY SPEC G"""
from aur import *; import math, json
db,key,spec,G=sys.argv[1],sys.argv[2],sys.argv[3],float(sys.argv[4])
s=[o for o in load_ours(db) if o.name==key][0]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
g=[a for a,m in s.mem.items() if mc.SPEC_NAMES.get(m[0])==spec][0]; N=struck(s)
T_=sorted({c[0] for c in s.casts if c[1]==spec and c[0]>=0}); tot=0
tank=[a for a,m in s.mem.items() if m[0] in (104,268,73,66,250,581)][0]
def pos(q,t): return d.execute('select x/100.,y/100.,flags,hp from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1',(q,s.run,s.st+t*1000)).fetchone()
def near(t,p):
    r=d.execute('select unit,x/100.,y/100.,hp from creature_sample where run_id=? and instance_id=? and t between ? and ?',(s.run,s.inst,s.st+t*1000-600,s.st+t*1000)).fetchall()
    return sorted(round(math.dist(p[:2],(x,y)),1) for u,x,y,h in r if h)
for a,z in zip(T_,T_[1:]):
    k=N.get(int(a+1))
    if z-a>G and k is not None and k>=2 and a<620:
        tot+=z-a; p,q=pos(g,a+.5),pos(g,z); t0=pos(tank,a+.5)
        n=near(a+1,p); last=[SPELLS.name(c[2]) for c in s.casts if c[1]==spec and c[0]==a]; nx=[SPELLS.name(c[2]) for c in s.casts if c[1]==spec and c[0]==z]
        ev=C.Counter(f'{f}.{ty}:'+str({k_:v for k_,v in json.loads(pl).items() if k_ in('result','why','reason','what','by','spell','claim','owner','goal','mode')})[:110] for f,ty,pl in d.execute("select feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and feature not in ('chain','heal')",(s.run,g,s.st+a*1000+300,s.st+z*1000-100)))
        print(f'{a:6.1f} {z-a:4.1f}s bin{k} {last}->{nx} moved {math.dist(p[:2],q[:2]):.0f} tank {math.dist(p[:2],t0[:2]):.0f} flags {p[2]},{q[2]} near {n[:3]} n8 {sum(x<8 for x in n)}/{len(n)} |',' ; '.join(f'{v}x {e}' for e,v in ev.most_common(4)))
print('total',round(tot))
