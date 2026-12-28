import json,sys
exec(open('agg.py').read().split('rank=[]')[0])
spec=sys.argv[1]; bs=sys.argv[2].split(',') if len(sys.argv)>2 else list(B)
import collections
T=collections.defaultdict(lambda:[0]*8); S=[0,0]
for b in bs:
  for r,n in G.items():
    d=json.load(open(f'w/audit.{r}.{b}.json')); ts=d['sections'][0]['tables']
    cs={x[0]:(x[2],x[5]) for x in ts[0]['rows']}
    if spec not in cs: continue
    # every log weighs alike
    S[0]+=1
    for t in ts:
      if t['title'].startswith(spec+': abilities'):
        for x in t['rows']:
          k=x[1]; v=T[k]
          for i,j in enumerate((2,3,5,7,8,9,11,12)):
            pass
          rc,oc=f(x[2]),f(x[8])
          v[0]+=rc; v[1]+=oc
          rh=f(x[7])/f(x[5])*60 if f(x[5]) else 0; oh=f(x[12])/f(x[11])*60 if f(x[11]) else 0
          v[2]+=rh; v[3]+=oh; v[4]+=f(x[7]); v[5]+=f(x[12])
n=S[0]
print(f"{spec}: mean of {n} windows; casts a min ref/ours, hits a min, per hit k, k a second")
for k,v in sorted(T.items(),key=lambda z:-(z[1][4]+z[1][5])):
    if v[4]+v[5]==0 and v[0]+v[1]<.8*n: continue
    print(f"{k[:38]:38} {v[0]/n:5.1f}/{v[1]/n:5.1f}  {v[2]/n:6.1f}/{v[3]/n:6.1f}  {(v[4]/v[2]*60/1e3 if v[2] else 0):6.1f}/{(v[5]/v[3]*60/1e3 if v[3] else 0):6.1f}  {v[4]/n/1e3:5.1f}/{v[5]/n/1e3:5.1f}  {(v[5]-v[4])/n/1e3:+5.1f}")
