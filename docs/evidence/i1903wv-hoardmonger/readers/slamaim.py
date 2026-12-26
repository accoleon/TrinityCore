"""slamaim.py: the facing the slam is struck with (boss samples from 0.4 s into the cast to the landing) against where each player stood as the cast began: whom it is aimed at, how long it holds"""
import pickle,glob,math,collections,sys
sys.path.insert(0,'r')
from slamlog import *
C=collections.Counter(); hold=[]; D=collections.defaultdict(list); off=[]; spec=collections.Counter(); ex=[]; meleeonly=collections.Counter(); dist=[]
R={(r['rid'],round(r['t'],2)):r for r in pickle.load(open('slamlog.pkl','rb'))}
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['players']; act=d['actors']
    bk=[k for k in d['pos'] if k.split('.')[0].isdigit() and act.get(int(k.split('.')[0]),('',))[0]=='The Hoardmonger']
    if not bk: continue
    BT=sorted(s for k in bk for s in d['pos'][k]); tr={p:sorted(d['pos'].get(f'{p}.0',[])) for p in pl}
    for (rid,_),r in R.items():
        if rid!=d['rid']: continue
        t,l=r['t'],r['land']; fs=[s for s in BT if t+.4<=s[0]<=l+.05]
        if len(fs)<2: C['no facing']+=1; continue
        face=fs[-1][3]; hold.append(max(dif(s[3],face) for s in fs))
        first=next((s[0]-t for s in BT if t-.3<=s[0] and dif(s[3],face)<.02),None); off.append(first)
        a=[]
        for p in pl:
            x=lin(tr[p],t,3)
            if x: a.append((dif(math.atan2(x[1]-fs[-1][2],x[0]-fs[-1][1]),face),pl[p]['role'],p,math.dist(x,fs[-1][1:3])))
            if x: D[pl[p]['role']].append(a[-1][0])
        a.sort()
        C['slams']+=1
        if a and a[0][0]<.12: C['aimed at '+a[0][1]]+=1; spec[pl[a[0][2]]['spec']]+=1; dist.append(a[0][3])
        elif len(a)==5: C['at nobody (all five placed)']+=1
        else: C['open, not all placed']+=1
        if len(ex)<14: ex.append((rid,round(t,1),[(round(x[0],2),x[1],round(x[3],1)) for x in a]))
print(dict(C)); print('spread of the facing from 0.4 s on',q(hold)); print('facing reached, s from the begin',q([o for o in off if o is not None])); print(spec); print('yd to the aimed',q(dist))
for k,v in D.items(): print(k,'angle at the begin from the struck facing',q(v))
for e in ex: print(e)
# Only slams whose nearest player lies within 0.03 rad and whose next one is 0.12 rad or more off, all five placed
