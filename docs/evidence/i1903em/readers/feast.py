"""The finished Effigy casts in the 25 s before each Feast of Misery that found 2+ living members, by cause: what the damage dealers were ordered to and where
the Effigy stood. One line per kind of cast; then per Feast group (2+ such casts or fewer)."""
import pickle,collections,math,bisect,sys
from table import O,R,md,pc
rows=pickle.load(open('../scratch/rows.pkl','rb'))
import sqlite3
by=collections.defaultdict(list)
for r,seq in rows: by[(r['d'],r['k'])].append((r,seq))
tot=collections.Counter();yd=collections.defaultdict(list);tk=collections.defaultdict(list);age=collections.defaultdict(list);NF=collections.Counter();seen=set();led=collections.defaultdict(list)
for d in O:
    c=sqlite3.connect(f'../scratch/{d}.sqlite'); F=collections.defaultdict(list)
    import json
    for r,g,t,p in c.execute("select run_id,b.name,t,payload from event e join bot b using(guid) where subsystem='Combat' and feature='damage' and type='taken' and payload like '%\"spell\":1238725,%' order by t"):
        k=(r,g[-2:]); q=F[k]
        if q and t-q[-1][0]<5500: q[-1][1].add(g)
        else: q.append((t,{g}))
    for k,v in F.items():
        for t,who in v:
            if len(who)<3 or (d,k) not in by: continue
            L=[]
            for r,seq in by[(d,k)]:
                for x in r['c']:
                    if t-25000<=x<=t:
                        s=int((x-r['ts'])//1000)
                        if s<len(seq): L.append((r,s,seq[s][0]+(' (Effigy >8 yd from the tank)' if seq[s][3] is not None and seq[s][3]>9 else ''),seq[s]))
            two=len(L)>=2; NF[two]+=1
            for r,s,cc,q in L:
                tot[(two,cc)]+=1; led[(two,cc)].append(q[2]); age[(two,cc)].append(s)
print('Feasts on 3+ members: with 0-1 finished casts in the 25 s before',NF[False],', with 2+',NF[True])
for two in(True,False):
    print('2+ casts' if two else '0-1 casts')
    for (tw,cc),n in tot.most_common():
        if tw==two: print('   %4d  %-80s nearest member yd med %s  Effigy age s med %s'%(n,cc,md(led[(tw,cc)]),md(age[(tw,cc)])))
