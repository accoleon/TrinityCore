"""slamshare.py: of the players that stood 0.12 rad or more from every other player as the slam began, the share the slam was aimed at (0.03 rad), by role"""
import math,pickle,sys,collections
sys.path.insert(0,'r')
from slamlog import *
R=pickle.load(open('slamlog.pkl','rb')); by=collections.defaultdict(list); n=collections.Counter()
for r in R: by[r['rid']].append(r)
for rid,v in by.items():
    d=pickle.load(open(f'logs/{rid}.pkl','rb')); pl=d['players']; act=d['actors']
    BT=sorted(s for k in d['pos'] if k.split('.')[0].isdigit() and act.get(int(k.split('.')[0]),('',))[0]=='The Hoardmonger' for s in d['pos'][k]); tr={p:sorted(d['pos'].get(f'{p}.0',[])) for p in pl}
    for r in v:
        f=[s for s in BT if r['t']+.4<=s[0]<=r['land']+.05][-1]; a={}
        for p in pl:
            x=lin(tr[p],r['t'],3)
            if x: a[p]=math.atan2(x[1]-f[2],x[0]-f[1])
        if len(a)<5: continue
        for p in a:
            if all(dif(a[p],a[o])>=.12 for o in a if o!=p): n[pl[p]['role'],dif(a[p],f[3])<=.03]+=1
for ro in('tank','healer','dps'): print(ro,'alone in its direction',n[ro,True]+n[ro,False],'aimed at',n[ro,True],round(n[ro,True]/max(1,n[ro,True]+n[ro,False]),2))
