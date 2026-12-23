import pickle,collections as C,statistics as S,sys
O,N=pickle.load(open('boss.pkl','rb'))
import importlib.machinery,sys
sys.path[:0]=['/home/accoleon/wowmidnight/stacks/active/i1903my/tree/docs/evidence/i1903mn/readers'];sys.dont_write_bytecode=True
import abil; sp=abil.mpc.Spells(); sp.names.update(N)
bn={'Hoardmonger':241812,'Sentinel':244100,'Nalorakk':246404}
for b in bn:
  for who in ('Subtlety','Arms','Elemental'):
    print(f'\n=== {b} {who}')
    T={}
    for sd in ('ref','log','oursa','oursb'):
        v=[x for x in O if x['side']==sd and x['who']==who and x['boss']==b and x['hi']-x['lo']>40]
        if not v: continue
        s=sum(x['hi']-x['lo'] for x in v); D=C.Counter()
        for x in v:
            for q in x['dm']: D[q[5]]+=q[2]
        bs=0
        tg=C.defaultdict(set)
        for i,x in enumerate(v):
            for q in x['dm']: tg[i,int(q[0])].add(q[6])
        print(f"{sd:6} n{len(v)} {s/len(v):5.0f}s [{' '.join('%.0f'%(x['hi']-x['lo']) for x in v)}] total {sum(D.values())/s/1e3:5.0f}k boss {D[bn[b]]/s/1e3:5.0f}k targets/s {sum(map(len,tg.values()))/s:.2f} rest: "+' '.join(f'{k}:{q/s/1e3:.0f}' for k,q in D.most_common(6) if k!=bn[b]))
        A=C.defaultdict(lambda:[0,0,0,[],0,0])
        for x in v:
            for q in x['dm']:
                k=('pet ' if q[3] else '')+sp.name(q[1]); a=A[k]; a[0]+=q[2]; a[1]+=1; a[2]+=q[4]
                if q[5]==bn[b]: a[5]+=q[2]
                if not q[4] and not q[7] and q[5]==bn[b]: a[3].append(q[2])
            for t,y in x['cs']: A[sp.name(y)][4]+=1
        T[sd]={k:(a[4]/s*60,a[1]/s*60,S.median(a[3]) if a[3] else 0,100*a[2]/a[1] if a[1] else 0,a[0]/s/1e3,a[5]/s/1e3) for k,a in A.items()}
    ks=set().union(*T.values())
    r=lambda k,sd:T.get(sd,{}).get(k)
    print(f"{'ability':32}"+' | '.join(f'{x+": c/m h/m med crit k/s boss":^40}' for x in T))
    for k in sorted(ks,key=lambda k:-((r(k,'ref') or [0]*6)[4]-(r(k,'oursa') or [0]*6)[4])):
        if max((T[x].get(k) or [0]*6)[4] for x in T)<1.5 and max((T[x].get(k) or [0]*6)[0] for x in T)<.5: continue
        print(f'{k[:31]:32}'+' | '.join(('%6.1f%6.0f%8.0f%5.0f%7.1f%6.1f'%r(k,x) if r(k,x) else ' '*38).ljust(40) for x in T))
