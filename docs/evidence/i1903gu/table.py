import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
R=pickle.load(open('/tmp/gu/dist.pkl','rb'))
def arr(ser):  # seconds until 3 s in a row within 8 yd
    k=[(i,a[0]<=8) for i,a in enumerate(ser) if a]
    for j,(i,z) in enumerate(k):
        if z and all(q for _,q in k[j:j+3]): return i
print('source of the places, seconds:',{NAME[e]:dict(C.Counter((a[5] if a else 'none') for r in R if r['e']==e for a in r['ser'])) for e in NAME})
print('%-7s %-4s %-22s %4s %5s %6s %7s %8s %8s %6s %8s %8s'%('entry','key','first hit','n','life','d hit','near %','s to in','never in','s out','d death','covered%'))
for e in NAME:
  for lv in(20,24):
    for b in(True,False):
        q=[r for r in R if r['e']==e and level(r['p'])==lv and r['before']==b and r['dead'] and len(r['ser'])>=1]
        if not q: continue
        S=[[a for a in r['ser'] if a] for r in q]; ok=[(r,s) for r,s in zip(q,S) if s]
        a_=[arr(r['ser']) for r,_ in ok]
        print('%-7s +%-3d %-22s %4d %5s %6s %7s %8s %8d %6s %8s %8d'%(NAME[e],lv,'before a first death' if b else 'after one',len(q),med([r['end']-r['first'] for r in q]),med([r['ser'][0][0] for r in q if r['ser'][0]]),med([100*sum(z[0]<=8 for z in s)/len(s) for _,s in ok]),med([x for x in a_ if x is not None]),sum(x is None for x in a_),med([sum(z[0]>8 for z in s) for _,s in ok]),med([r['ser'][-1][0] for r in q if r['ser'][-1]]),100*sum(map(len,S))/max(1,sum(len(r['ser']) for r in q))))
