import sys; sys.path.insert(0,'/tmp/ob')
from d import *; from sum import casts; import math,pickle
# healer in the draw, first draw to stand: seconds still or slow by its distance to the tank, casts with a cast time, target.assist, stands
ab=pickle.load(open('/tmp/ob/logev.pkl','rb'))['ab']
for k in keys(sys.argv[2] if len(sys.argv)>2 else '24460440'):
    g={k['M'][x][2]:x for x in k['M']}; h=g['healer']
    stand=[e[0] for e in ev(k,['chain'],5,140,g['tank']) if e[5].get('result')=='stand'][0]
    q=lambda gg:c.execute("select (t-?)/1000.0,x/100.0,y/100.0,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t",(k['s'],k['run'],gg,k['s']+18000,k['s']+int(stand*1000))).fetchall()
    H=q(h);T=q(g['tank']); still=0;far=0;mx=0;out=[];cur=None;st=C.Counter()
    fl=[(e[0],e[2]+'.'+(e[5].get('what') or '')) for e in ev(k,['posture','hazard','order'],18,stand,h) if e[2] in('spacing','avoid')]
    for p,r in zip(H,H[1:]):
        t=min(T,key=lambda z:abs(z[0]-r[0])); d=math.dist(r[1:3],t[1:3]); v=math.dist(p[1:3],r[1:3])/max(.01,r[0]-p[0]); mx=max(mx,d)
        if v<3: 
            still+=r[0]-p[0]
            if cur and p[0]-cur[1]<.1: cur[1]=r[0];cur[3]=d
            else: cur=[p[0],r[0],d,d]; out.append(cur)
        else: cur=None
    cs=casts(k,h,18,stand)
    print('==',k['name'],'still %.1f s of %.1f, max yd %d'%(still,stand-18,mx))
    for a,b,d1,d2 in out:
        if b-a>=.9: print('   still %.1f-%.1f tank %d->%d yd'%(a,b,d1,d2),[ '%s@%.1f'%(ab.get(s,s),t) for t,s in cs if a-.3<=t<=b+.3], [ w for t,w in fl if a-.3<=t<=b][:9])
