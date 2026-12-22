"""Power at a cast by 5 s of the stand: Feral and Outlaw Energy, reference and ours (power_before)."""
import sys; sys.path.insert(0,'/tmp/gs')
from common import *; from clean import window
r=[r for r in R.values() if r['level']==24][0]
s=[s for s in refs() if s['level']==24][0]; a=crowd(s)[2][0][0]
for sp in('Feral','Outlaw'):
    p=[q for q,v in s['who'].items() if v==sp][0]
    cr=[c for c in r['casts'] if c[1]==p and c[2]=='cast' and c[8] and a-6<=c[0]<a+60]
    if sp=='Feral': print(cr[0][8])
    o=C.defaultdict(list)
    for c in cr:
        for z in c[8]:
            if z.get('type')==3: o[int((c[0]-a)//5)*5].append(z['amount'])
    m=C.defaultdict(list)
    for q in ours():
        w=window(q)
        if not w: continue
        g=[x for x,v in q['who'].items() if v==sp][0]
        for t,b,f,x,y,d in q['raw']['rows']:
            if b==g and f=='rotation.cast_verified' and w[0]-6<=t<w[1] and d.get('power_before',-1)>=0: m[int((t-w[0])//5)*5].append(d['power_before'])
    print(sp,'ref median Energy',{k:(round(st.median(v)),round(min(v))) for k,v in sorted(o.items())}); print('   ours',{k:(round(st.median(v)),round(min(v))) for k,v in sorted(m.items())})
