"""dmg.py PKL...: per pull, damage a member (M and M/s) by creature, curves per 5 s, first blows, and the health a pull needed."""
import pickle,sys,collections as C,json,os
from pathlib import Path
def pulls(d):
    cr=[x for x in d['cr'].values() if x['entry'] and not x['name'].endswith('Totem') and 'Roach' not in x['name'] and (x['dead'] or sum(x['dmg'].values())>1e6)]
    cr.sort(key=lambda x:x['first']); P=[]
    n=[x for x in cr if x['entry']==244889]
    for x in cr:
        e=x['dead'] or x['last']; x['end']=e
        if x['entry']==244889: continue
        if P and x['first']<=P[-1][1]+1: P[-1][1]=max(P[-1][1],e); P[-1][2].append(x)
        else: P.append([x['first'],e,[x]])
    for x in n: P.append([x['first'],x['end'],[x]])
    return P
if __name__=='__main__':
  for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); print('==',d['name'],d['level'])
    for s,e,xs in pulls(d):
        ms=C.Counter(); curve=C.defaultdict(C.Counter)
        for t,m,n,i,v,tg,_ in d['done']:
            if s<=t<=e: ms[m]+=v; curve[int((t-s)//5)][m]+=v
        T=sum(ms.values())
        print(f"  pull +{s-d['a']:.0f} {e-s:.0f} s  damage {T/1e6:.0f} M: "+', '.join(f"{m} {v/1e6:.0f} ({v/(e-s)/1e3:.0f}k/s)" for m,v in ms.most_common()))
        print('     per 5 s M/s: '+' '.join(f"{sum(curve[k].values())/5e6:.1f}" for k in range(int((e-s)//5)+1)))
        for x in xs: print(f"       {x['name'][:20]:20s} took {sum(x['dmg'].values())/1e6:5.1f} of {(x['maxhp'] or 0)/1e6:.1f}  +{x['first']-s:.0f}..{x['end']-s:.0f}")
