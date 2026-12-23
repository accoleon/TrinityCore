from lib import *
D=load(); T={g:Track(v) for g,v in D['track'].items()}
F=fights(D); E=episodes(D)
print('combat s per key', {KEY[p]:round(sum(b-a for a,b in v)/1000) for p,v in sorted(F.items())})
print('episodes',len(E),'with a walk',sum(bool(e[3]) for e in E),'picks',sum(len(e[3]) for e in E))
C=collections.Counter(); S=collections.Counter(); K=collections.Counter(); N=collections.Counter()
for g,a,b,p in E:
    r=role(g); C[r]+=1; S[r]+=(b-a)/1000; N[r]+=len(p); K[KEY[party(g)]]+=1
print('role: episodes, held s, picks a key'); 
for r in ROLE: print(' ',r,round(C[r]/8,1),round(S[r]/8,1),round(N[r]/8,1))
print(K)
bh=collections.defaultdict(lambda:[0,0.])
for g,a,b,p in E:
    n=(p[0]['haz'].get('spell') or p[0]['haz'].get('source') or '?') if p else 'no walk'
    bh[n][0]+=1; bh[n][1]+=(b-a)/1000
print('episodes by hazard: a key, held s a key')
for k,v in sorted(bh.items(),key=lambda x:-x[1][1]): print('  %-28s %6.1f %6.1f'%(k,v[0]/8,v[1]/8))
