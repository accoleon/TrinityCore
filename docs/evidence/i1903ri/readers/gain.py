"""worth of the stalls (seconds x the member's mean damage a second at that number of creatures) and of the empty area casts
(energy or cooldown lost x damage of the cast at that number), M a key; and of the Consecration strikes missing"""
import sys,sqlite3,json,math,bisect,collections as C,statistics as st; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S); J='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
DB={t:sqlite3.connect(f'file:{J}{t}.sqlite?mode=ro',uri=True) for t in('qr','qz')}
bk=lambda n:0 if n<1 else 1 if n<4 else 2 if n<8 else 3
for g,ss in G.items():
    if g.startswith('log'): continue
    keys=[k for k,x in S.items() if any(x is y for y in ss)]; n=len(ss); out=[]
    for sp,aid in(('Subtlety',197835),('Arms',845)):
        D=C.Counter();N=C.Counter();sec=0;w=0
        for x in ss:
            for i in range(len(x.alive)): N[bk(len(x.alive[i]))]+=1; D[bk(len(x.alive[i]))]+=x.dmg[sp][i]
        rate={b:D[b]/N[b] for b in N}
        hit=C.Counter();hc=C.Counter();emp=C.Counter()
        for k in keys:
            x=S[k]; gd=next(q for q,v in x.s['members'].items() if v[0]==sp); s0=x.s['start']
            r=[(t,json.loads(p),X,Y) for t,X,Y,p in DB[k[:2]].execute("select t,x,y,payload from event where run_id=2 and guid=? and feature='spacing' and type='posture' and (payload like '%take_spot_behind%' or payload like '%ground_walk%') order by t",(gd,))]
            W=[(i,q) for i,q in enumerate(r) if q[1]['what']=='ground_walk']
            for (i,a),(j,b) in zip(W,W[1:]):
                if b[0]-a[0]<5000 and j>i+1 and math.dist(a[2:],b[2:])<8 and b[1].get('way_yd',0)>15:
                    s=int((a[0]-s0)/1000); d=(b[0]-a[0])/1000; sec+=d; w+=d*rate[bk(len(x.alive[s]))]
            T=sorted((d[0],d[3]) for d in x.s['d'] if d[1]==sp and d[2]==aid); tt=[q[0] for q in T]
            for t,s in x.s['c'][sp]:
                if s!=aid: continue
                b=bk(len(x.alive[int(t)])); i=bisect.bisect_left(tt,t-1.3); j=bisect.bisect_right(tt,t+1.2)
                if j<=i: emp[b]+=1
                else: hit[b]+=sum(q[1] for q in T[i:j]); hc[b]+=1
        e=sum(emp[b]*hit[b]/max(1,hc[b]) for b in emp)
        out.append(f"{sp}: stalls {sec/n:.1f} s = {w/n/1e6:.1f}M; empty casts {sum(emp.values())/n:.1f} = {e/n/1e6:.1f}M (that cast's own damage)")
    con=sum(d[3] for x in ss for d in x.s['d'] if d[1]=='Holy' and d[2] in(81297,433808))/n/1e6
    J1=sum(s==275773 for x in ss for t,s in x.s['c']['Holy'])/n; H=sum(s==1241413 for x in ss for t,s in x.s['c']['Holy'])/n
    cd=sum(d[3] for x in ss for d in x.s['d'] if d[1]=='Holy' and d[2]==81297)/n/1e6
    out.append(f"Holy: Consecration {cd:.1f}M (with Divine Guidance {con:.1f}M), Judgments {J1:.0f} Hammers {H:.0f}: strikes x{(J1+H)*17/(J1*15):.2f} = +{cd*((J1+H)*17/(max(1,J1)*15)-1):.1f}M")
    print(g,' || '.join(out))
