import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
s='Warrior-Arms'
def go(srcs):
    R=C.defaultdict(list); K=[];iv=[]
    for p in srcs:
        av=spans(p['a'],{107574},1); H=C.defaultdict(list)
        for x in p['d']:
            if x[1]==167105: H[x[4]].append(x[0])
        allcs=sorted({round(t,1) for v in H.values() for t in v}); iv+= [b-a for a,b in zip(allcs,allcs[1:]) if b-a>3]
        hs=[]
        for t,x in sorted(p['c']):
            if x in(1269383,): hs.append(t)
        prev=0
        for t in allcs:
            K.append(sum(1 for y in {round(q,0) for q in [z[0] for z in p['d'] if z[1]==1269383]} if prev<y<t)); prev=t
        for x in p['d']:
            if x[1] not in(845,446005,50622,260798) or x[3] or x[6] or x[5] in BOSS: continue
            if any(u<=x[0]<=v for u,v in av): continue
            l=[x[0]-t for t in H[x[4]] if t<=x[0]]
            b=min(l) if l else 99
            R[(x[1],min(int(b//1.5),12) if b<18 else 99)].append(x[2])
    return R,K,iv
A=go([X[s] for r,X in D['ref'].items() if s in X]); B=go([X[s] for X in D['ours'].values()])
for i in(845,446005,50622,260798):
    for n,(R,K,iv) in(('logs',A),('ours',B)):
        z=S.median(R[(i,99)]); print(i,n,'base %.1f'%(z/1000),' '.join('%.1fs:%.2f(%d)'%(k*1.5,S.median(R[(i,k)])/z,len(R[(i,k)])) for k in range(0,13) if len(R[(i,k)])>8))
print('Heroic Strikes before a CS logs',C.Counter(A[1]),'ours',C.Counter(B[1])); print('intervals',S.quantiles(A[2],n=4),S.quantiles(B[2],n=4))
