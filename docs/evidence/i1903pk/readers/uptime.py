"""Main-hand swing time lost and damage lost while the hazard owner holds a bot, against its own windows beside the episode."""
from lib import *
D=load(); T={g:Track(v) for g,v in D['track'].items()}; F=fights(D); E=episodes(D)
W=collections.defaultdict(list); DM=collections.defaultdict(list); DA=collections.defaultdict(list)
for t,g,h,o in D['white']:
    if h=='main': W[g].append(t)
for r in D['done']:
    if r[5] and 95<=r[1]<=134: DM[r[1]].append(r[0]); DA[r[1]].append(r[3])
CUM={g:[0] for g in DM}
for g in DM:
    s=0
    for a in DA[g]: s+=a; CUM[g].append(s)
def nw(g,a,b): return bisect.bisect_left(W[g],b)-bisect.bisect_left(W[g],a)
def dm(g,a,b): return CUM[g][bisect.bisect_left(DM[g],b)]-CUM[g][bisect.bisect_left(DM[g],a)]
def infight(p,a,b): return sum(max(0,min(b,y)-max(a,x)) for x,y in F[p])
EB=collections.defaultdict(list)
for g,a,b,p in E: EB[g].append((a,b))
def free(g,a,b):
    """sub-stretches of [a,b] inside a fight and outside every episode (each grown by 1 s)"""
    segs=[(max(a,x),min(b,y)) for x,y in F[party(g)] if min(b,y)>max(a,x)]
    for x,y in EB[g]:
        y+=1000
        if y<a or x>b: continue
        n=[]
        for u,v in segs:
            if x>u: n.append((u,min(v,x)))
            if y<v: n.append((max(u,y),v))
        segs=[(u,v) for u,v in n if v>u]
    return segs
def lost(g,a,b):
    """(seconds of swings lost, damage lost, swings expected, made, damage expected) of [a,b] against the free time of the 8 s on each side"""
    if infight(party(g),a,b)<0.8*(b-a): return None
    s=free(g,a-8000,b+8000); d=sum(v-u for u,v in s)
    if d<3000: return None
    w=sum(nw(g,u,v) for u,v in s)/d; m=sum(dm(g,u,v) for u,v in s)/d
    return ((w*(b-a)-nw(g,a,b))/w/1000 if w>0 else 0.0, m*(b-a)-dm(g,a,b), w*(b-a), nw(g,a,b), m*(b-a))
if __name__=='__main__':
    for nm,keyf in (('role',lambda g,p:role(g)),('hazard',lambda g,p:(p[0]['haz'].get('spell') or p[0]['haz'].get('source') or '?') if p else 'no walk'),('level',lambda g,p:KEY[party(g)][2:])):
        A=collections.defaultdict(lambda:[0,0,0,0,0,0,0])
        for g,a,b,p in E:
            r=lost(g,a,b+1000); k=keyf(g,p); v=A[k]; v[0]+=1
            if r is None: v[1]+=1; continue
            v[2]+=(b-a+1000)/1000
            if role(g)!='ele': v[3]+=r[2]; v[4]+=r[3]
            v[5]+=r[1]; v[6]+=r[4]
        print(f'--- by {nm}: episodes, not judged, s (with 1 s after), main-hand swings expected / made, damage lost M a key, share of expected lost')
        for k,v in sorted(A.items(),key=lambda x:-x[1][5]): print('  %-24s %5d %5d %7.0f %6.0f %6.0f %8.1f %5.0f%%'%(k,v[0],v[1],v[2],v[3],v[4],v[5]/8e6,100*v[5]/max(v[6],1)))
    print('party damage M a key',sum(CUM[g][-1] for g in CUM)/8e6)
    for r in ROLE:
        gs=[g for g in CUM if role(g)==r]; print(r,'damage M a key',round(sum(CUM[g][-1] for g in gs)/8e6),'swings/s in fights',round(sum(len(W[g]) for g in gs)/sum(infight(party(g),0,1e15) for g in gs)*1000,3))
