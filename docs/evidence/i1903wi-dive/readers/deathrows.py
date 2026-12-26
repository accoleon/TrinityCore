"""deathrows.py FILE.sqlite TICK.txt: every death to the second gather's end: second, wall clock, member, killer, health each 2 s over the last 6 s, damage by ability of the last 6 s, yards to the healer and the
tank, own defensives and externals ready (as the `died` row reads them: left ms 0), Forbearance 25771 (seconds left), the longest gap of the party's rows in the 10 s before it and the world tick sampled last (ms)."""
from hunger import *
from lows import nm
import math,datetime,zoneinfo
f,tk=sys.argv[1:3];c=sqlite3.connect(f);TK=[tuple(map(float,l.split()[:2])) for l in open(tk) if len(l.split())>=2]
n=0;late=0
for K in keys(f):
    e=next((t for t,g,ft,ty,d in K['ev'] if ft=='pull' and ty=='pull' and d.get('result')=='cleared' and (d.get('pull_n') or 0)>=2),HI)
    he,ta=(next(x for x,m in K['members'].items() if m[2]==r) for r in('healer','tank'))
    ts=sorted({p[0] for g in K['members'] for p in K['pos'].get(g,())}|{x[0] for x in K['taken']+K['dealt']})
    for t,g in sorted(K['dead']):
        if t>e: continue
        p=next((d for x,h,ft,ty,d in K['ev'] if h==g and ty=='died' and abs(x-t)<.2),{});r=p.get('ready') or {}
        z=[near(K,g,t-s) for s in(6,4,2)];a,b,q_=near(K,g,t-.5),near(K,he,t-.5),near(K,ta,t-.5);D=lambda u,v:round(math.dist(u[1:3],v[1:3])) if u and v else None
        s=C.Counter()
        for x in K['taken']:
            if x[1]==g and t-6<=x[0]<=t+.1: s[nm(K,x[4]) if x[4] else 'melee']+=x[5]
        tot=sum(s.values()) or 1
        w=K['start']/1000+t;fb=c.execute("select t,duration_ms from member_aura where run_id=? and guid=? and spell=25771 and t<=? order by t desc limit 1",(K['run'],g,K['start']+t*1000)).fetchone()
        left=(fb[0]+(fb[1] or 30000)-K['start']-t*1000)/1000 if fb else 0
        gap=max([y-x for x,y in zip(ts,ts[1:]) if t-10<=y<=t] or [0]);tick=[v for u,v in TK if u<=w][-1:]
        n+=1;late+=gap>=1 or (tick and tick[0]>=200)
        print(f"{K['label'].split()[1]} {t:.0f} s {datetime.datetime.fromtimestamp(w,zoneinfo.ZoneInfo('America/Los_Angeles')):%H:%M:%S} {SP.get(K['members'][g][1],'?')} by {p.get('killer_name')} | health "+' '.join(f"{100*x[3]/x[4]:.0f}%" if x and x[4] else '?' for x in z)+f" | "+', '.join(f'{k} {v/tot:.0%}' for k,v in s.most_common(3))+f" | healer {D(a,b)} yd, tank {D(a,q_)} yd | own ready {[nm(K,o[0]) for o in r.get('own',[]) if not o[1]]} externals ready {[nm(K,o[1]) for o in r.get('externals',[]) if not o[2]]} Forbearance {max(0,left):.0f} s | gap {gap:.1f} s tick {tick}")
print(f"{n} deaths, {late} with a gap of 1 s in the 10 s before or a sampled tick of 200 ms and more")
