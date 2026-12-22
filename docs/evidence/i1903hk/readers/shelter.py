# The eight shelter pulls of party run 3: the clear shelters in reach when the member first got its order there (straight line x 1.3 for the walk)
import re,sys,json,math,sqlite3
sys.argv=sys.argv[:1]
exec(open("rank2.py").read().split("print(len(gr)")[0])
src=open('/home/accoleon/wowmidnight/stacks/active/i1903hk/tree/src/server/scripts/QuelThalas/DenOfNalorakk/instance_den_of_nalorakk.cpp').read()
b=src[src.index('ShelterPatches'):];b=b[:b.index('};')]
P=[tuple(float(v.rstrip('f')) for v in re.findall(r'-?\d+\.?\d*f?',l)[:5]) for l in b.split('\n') if l.strip().startswith('{ ')]
print(len(P),'shelters')
c=sqlite3.connect("file:pr3.sqlite?mode=ro",uri=True)
for g in out:
    if g['d']['spawn_id'] not in(12195053,12195062):continue
    v=N[g['v']];tt=g['tt'];d=g['d'];last=None
    R=c.execute("select t,x,y,payload from event where run_id=2 and guid=? and feature='shelter' and type='target' and t between ? and ? order by t",(v,tt-60000,tt+50)).fetchall()
    for t,x,y,p in R:
        p=json.loads(p)
        if p.get('spot_x') and math.hypot(p['spot_x']-d['x'],p['spot_y']-d['y'])<22:last=(t,x,y,p);break
    if not last:print(g['s'],'no order row',len(R));continue
    t,x,y,p=last;left=p['ms_until_wind']+(0 if p['phase']!='wind' else 0)
    L=sorted((round(math.hypot(q[0]-x,q[1]-y)*1.3/8.0*1000),i) for i,q in enumerate(P) if math.hypot(q[0]-d['x'],q[1]-d['y'])>22)
    print(g['s'],g['v'][:-2],'order %.1f s before the wake, via %s, wind in %d ms, deaths %d; nearest other shelters walk ms %s -> %s'%((tt-t)/1000,p.get('via'),left,g['deaths'],L[:3],'other' if L[0][0]<=left+1500 else 'hold before the pack'))
