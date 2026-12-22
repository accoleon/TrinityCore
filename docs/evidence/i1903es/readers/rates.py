"""Healer hits per minute of our parties (landed, share of maximum health), as reference.txt counts the references'."""
import pickle,collections
from model import NAME
for F in ('hd.pkl','hd_dj.pkl'):
    D=pickle.load(open(F,'rb')); m=sum(max(0,(d['end']-d['t0'])/60000) for d in D); H=collections.defaultdict(list)
    for d in D:
        for t,q in d['hits']: H[(NAME.get(q['spell'],q['spell']),q['source'])].append((q['damage']+q['absorbed'])/q['max_hp'])
    print(F,len(D),'parties',round(m),'minutes from first contact to last fight, healer deaths',sum(len(d['deaths']) for d in D))
    for k,v in sorted(H.items(),key=lambda e:-sum(e[1]))[:16]: v.sort(); print(f'  {k[0]} / {k[1]}: {len(v)/m:.2f}/min med {v[len(v)//2]:.2f} max {v[-1]:.2f}')
