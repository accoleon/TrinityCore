"""replay2.py: (1) idle seconds in the walks of the way lane, the escort and the escape during which a creature of the pack was in the
member's reach: another melee dealer struck within 5 yd of the member (a ranged one: any dealer within 33 yd) within 0.75 s.
(2) returns to a ground area by the distance to its centre at the return: from 2.75 yd on, a spot 1.25 yd farther out is clear."""
import sys;sys.argv=['x']
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); G=C.defaultdict(list)
for x in o: G[x['run'],x['party'],x['sec'],x['t0']].append(x)
def at(L,T,t):
    i=bisect.bisect(T,t)-1
    if i<0 or i+1>=len(L): return None
    a,b=L[i],L[i+1]
    if b[0]-a[0]>4: return None
    f=(t-a[0])/max(1e-3,b[0]-a[0]); return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
P={}
for x in o:
    L=sorted([(t,a,b) for t,k,p,a,b in x['ev'] if a]+[tuple(d[:3]) for d in x['dpos'] if d[1]]); P[id(x)]=(L,[l[0] for l in L])
S=C.defaultdict(lambda:[0,0.0,0.0,0.0]); D=C.Counter(); DI=C.Counter(); DM=C.Counter()
for g in G.values():
    for x in g:
        if x['spec']=='Subtlety' or x['alive']<5: continue
        boss='trash' if x['sec']=='trash' or x['sec'].startswith('gather') else 'boss'; own=[];cur=None; dps=x['dmg']/x['alive']/1e6
        clr=None; ret=[]
        for t,k,p,px,py in x['ev']:
            if k in('owner.claim','owner.release'):
                d=json.loads(p)
                if cur: own.append((cur[0],t,cur[1])); cur=None
                if k=='owner.claim' and (d['owner'] in('way','hazard') or d['caller']=='UpdateCasterEscort'): cur=(t,d['owner']+' '+boss)
            if k=='avoid.hazard':
                d=json.loads(p)
                if d['what']=='clear': clr=t
                else:
                    if clr is not None and t-clr<1.5 and px and d.get('hazard_x'): ret.append((t,math.hypot(px-d['hazard_x'],py-d['hazard_y']),d.get('spell')))
                    clr=None
        for i,(t,yd,sp) in enumerate(ret):
            e=min(t+2.5,ret[i+1][0] if i+1<len(ret) else 1e9); w=sum(max(0,min(q,e)-max(p,t)) for p,q in x['gaps'])
            b='edge (2.75 yd or more)' if yd>=2.75 else 'deep'; b=(sp if sp=='Rotten Ground' else 'other',b); D[b]+=1; DI[b]+=w; DM[b]+=w*dps
        L,T=P[id(x)]; melee=x['spec']!='Elemental'
        near=[y for y in g if y is not x and (y['spec']!='Elemental' or not melee)]
        for a,b,k in own:
            for p,q in x['gaps']:
                s=max(a,p); e=min(b,q)
                while s<e:
                    h=min(.25,e-s); m=at(L,T,s); s0=S[k]; s0[1]+=h
                    if m:
                        hit=False
                        for y in near:
                            ds=y['dpos']; ts=y.setdefault('_t',[d[0] for d in ds]); i=bisect.bisect(ts,s-.75)
                            while i<len(ds) and ds[i][0]<=s+.75:
                                if ds[i][1] and math.hypot(ds[i][1]-m[0],ds[i][2]-m[1])<=(5 if melee else 33): hit=True;break
                                i+=1
                            if hit: break
                        if hit: s0[2]+=h; s0[3]+=h*dps
                    s+=h
print('walk owner: idle s, of it with a creature in reach s, M')
for k,v in S.items(): print(f"{k:16} {v[1]:6.0f} {v[2]:6.0f} {v[3]:5.0f}")
print('returns to an area within 1.5 s: n, idle s in the next 2.5 s, M')
for k in D: print(k,D[k],round(DI[k]),round(DM[k]))
