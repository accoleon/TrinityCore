"""castcount.py LOG.pkl OURS.pkl...: every spell each member cast in the stretch, a minute, the log beside the median of our keys (0 where a side has none). No spell is left out but racial and item ids the client names alike."""
import pickle,sys,collections as C,statistics as S
def span(d):
    cr=[x for x in d['cr'].values()]; n=[x for x in cr if x['name']=='Loa Speaker Nanea']
    return min(x['first'] for x in cr),max(x['last'] for x in n)
name={}
L=pickle.load(open(sys.argv[1],'rb')); s,e=span(L); lm=(e-s)/60; log=C.Counter()
for t,ty,m,n,i,tg,me in L['casts']:
    if ty=='cast' and me and isinstance(m,str) and s-3<=t<=e: log[m,n]+=1; name[i]=n
keys=[]
for f in sys.argv[2:]:
    d=pickle.load(open(f,'rb')); s,e=span(d); c=C.Counter()
    for t,m,ff,y,p in d['rows']:
        if y in('cast_verified','cast_unverified') and p.get('spell') and s-3<=t<=e: c[m,name.get(p['spell'],str(p['spell']))]+=1
    keys.append((c,(e-s)/60))
allk=set(log)|{k for c,_ in keys for k in c}
print(f'casts a minute; log {sys.argv[1].split("/")[-1]} {lm:.1f} min, ours {len(keys)} keys, median {S.median(m for _,m in keys):.1f} min')
for m in ('Blood','Holy','Arms','Elemental','Subtlety'):
    print('==',m)
    r=[(log[k]/lm,S.median(c[k]/mm for c,mm in keys),k[1]) for k in allk if k[0]==m]
    for a,b,n in sorted(r,key=lambda z:-max(z[0],z[1])):
        if max(a,b)>0: print(f'  {n:32} log {a:5.1f}  ours {b:5.1f}')
