"""lg2.py: idle seconds a 100 s of combat by event window, the +24 logs and ours."""
from logside import *
import cause
tr=lambda s: s=='trash' or s[:6]=='gather'
T=C.defaultdict(C.Counter)
def add(nm,sp,sec,x,kicks,dead,boon,pos,pt):
    g=x['gaps']; b='trash' if tr(sec) else sec; K=(sp,b,nm); T[K]['alive']+=x['alive']; T[K]['idle']+=sum(q-p for p,q in g)
    for p,q in g:
        if q-p<.3: continue
        i=max(0,bisect.bisect_left(pt,p)-1); j=min(len(pt)-1,bisect.bisect_right(pt,q)); d=sum(math.dist(u,v) for u,v in zip(pos[i:j],pos[i+1:j+1]))
        T[K]['walking' if d>3 else 'standing']+=q-p
    for nmw,ts,a,c in (('kick',kicks,5,2),('dead',dead,0.2,4),('boon',boon,20,8)):
        iv=uni([(t-a,t+c) for t in ts if x['lo']<=t<=x['hi']]); T[K][nmw]+=sum(ov(g,p,q) for p,q in iv); T[K]['n_'+nmw]+=sum(1 for t in ts if x['lo']<=t<=x['hi'])
for x in r:
    if x['spec']=='Subtlety' and x['run']!='26968381' or x['alive']<5: continue
    rf,pl,k,dt,dm,last,act=ref(x['run'])
    g=[a for a,p in pl.items() if p['spec'].split('-')[-1]==x['spec']]
    g=g[0]
    v=[(t[0],t[5]) for t in dm[g] if x['lo']<=t[0]<=x['hi']]
    dead=[]   # the creature it struck most in the last 2 s dies
    for u,tl in last.items():
        if not(x['lo']<=tl<=x['hi']): continue
        c=C.Counter(b for a,b in v if tl-1.5<=a<=tl+.05)
        if c and c.most_common(1)[0][0]==u: dead.append(tl)
    P=rf.positions().get(f'{g}.0',[]); 
    add('log',x['spec'],x['sec'],x,k.get(g,[]),dead,[t for t,n,ty in k.get(('inc',g),[]) if ty=='cast'],[p[1:3] for p in P],[p[0] for p in P])
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5: continue
    kicks=[t for t,k,p,_,_ in x['ev'] if k=='rotation.interrupt_outcome']
    dead=[t for t,k,p,_,_ in x['ev'] if k=='target.assist' and '"drop"' in p and ('it died' in p or 'gone from' in p)]
    boon=[t for t,k,p,_,_ in x['ev'] if k in('gate.use','boon.use','boon.used')]
    add('our',x['spec'],x['sec'],x,kicks,dead,boon,[p[1:] for p in x['dpos']],[p[0] for p in x['dpos']])
for K in sorted(T):
    c=T[K]; a=c['alive']/100
    print(f"{K[0]:9} {K[1]:18} {K[2]} alive {c['alive']:6.0f} per100s: idle {c['idle']/a:5.1f} walking {c['walking']/a:5.1f} standing {c['standing']/a:5.1f} | kick {c['kick']/a:4.1f} ({c['n_kick']/a:.2f}n) dead {c['dead']/a:4.1f} ({c['n_dead']/a:.2f}n) boon {c['boon']/a:4.1f} ({c['n_boon']}n)")
