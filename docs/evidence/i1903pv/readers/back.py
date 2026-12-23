import sys,json,math
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import deaths as d, walks as w
c=d.c; tot={}
R=c.execute("select t,guid,payload from event where run_id=3 and feature='recovery' and type='arrived' order by t").fetchall()
grp={}
for t,g,p in R:
    p=json.loads(p); n=d.nm[g]; k=n[-2:]
    P=w.pos(g,t-p['seconds']*1000,t+500); W=0; stand=0
    for a,b in zip(P,P[1:]):
        L=math.dist(a[1:],b[1:]); dt=(b[0]-a[0])/1000
        if L/dt<40:
            if L/dt>2: W+=L
            else: stand+=dt
    s=max(0,W-20)/14-1.5; grp.setdefault((k,p['group'],round((t-d.T[k])/90000)),[]).append((n[:-2],round((t-d.T[k])/1000),p['seconds'],round(W),round(stand),round(s)))
for k,v in grp.items(): print(k[0],v,'| last member saves',max(v,key=lambda q:q[1])[5])
print('regroup holds: member behind, yd, ride would save')
for t,g,p in c.execute("select t,guid,payload from event where run_id=3 and feature='lead' and type='regroup' order by t"):
    p=json.loads(p)
    if p.get('result')=='holding' and p.get('straggler_yd',0) and p['straggler_yd']>60: print(d.nm[g][-2:],round((t-d.T[d.nm[g][-2:]])/1000),{k:v for k,v in p.items() if k in('why','straggler','straggler_yd','crossing')},'save %.1f'%(p['straggler_yd']/14-1.5-20/14))
print('--- rideable share')
import math
T=json.load(open('/tmp/pv/terr.json')); G={}
for r in T: G.setdefault((round(r[0]/6),round(r[1]/6)),[]).append(r)
def ok(x,y):
    c=[r for i in(-1,0,1) for j in(-1,0,1) for r in G.get((round(x/6)+i,round(y/6)+j),[])]
    return min(c,key=lambda r:(r[0]-x)**2+(r[1]-y)**2)[4] if c else True
for t,g,p in R:
    p=json.loads(p); n=d.nm[g]; P=w.pos(g,t-p['seconds']*1000,t+500); best=cur=tot=0
    for a,b in zip(P,P[1:]):
        L=math.dist(a[1:],b[1:])
        if L/((b[0]-a[0])/1000)>=40: continue
        tot+=L; cur=cur+L if ok(*b[1:]) else 0; best=max(best,cur)
    s=(best-5)/14-1.5; print(n,round((t-d.T[n[-2:]])/1000),'%.0f s, way %.0f yd, longest stretch outdoors %.0f, ride saves %.0f'%(p['seconds'],tot,best,s if s>=2 else 0))
