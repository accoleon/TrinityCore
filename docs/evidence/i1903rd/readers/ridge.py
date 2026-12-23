"""ridge: per key from the first blow at pulls 25-27 to the Sentinel: seconds of fight/walk/wait, engaged pulls and holds"""
import sys,pickle,collections as C
sys.path.insert(0,'a/rd'); import mj,keys
for d in ('qr','qz'):
  for k in ('aa','ab','ac','ad'):
    P=pickle.load(open(f'{d}/{k}.pkl','rb')); o=keys.build(P); q=lambda *r:min((x[0] for n in r for x in o['pulls'].get(n,[])),default=None)
    a=q(25,26,27); b=o['kill']['Sentinel of Winter'][0]; c=C.Counter(o['cls'][int(a):int(b)])
    pl=' '.join(f"{r}:{min(x[0] for x in o['pulls'][r])-a:.0f}-{max((x[1] or 0) for x in o['pulls'][r])-a:.0f}" for r in range(22,30) if r in o['pulls'])
    print(d,k,f"ridge {a:.0f}-{b:.0f} {b-a:.0f}s",dict(c),pl)
    # runs of non fight
    i=int(a); out=[]
    while i<b:
        j=i
        while j<b and o['cls'][j]==o['cls'][i]: j+=1
        if o['cls'][i]!='fight' and j-i>=3: out.append(f"{o['cls'][i]} {i-a:.0f}-{j-a:.0f}")
        i=j
    print('    ',out)
