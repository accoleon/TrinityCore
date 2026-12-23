import json,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
R=json.load(open(W+'retail.json'))
ST={77505,118905,132168,132169,408,1833,179057,5211,163505,203123,207171,221562,30283,200166}
g=C.Counter();n=0
for x in R['units']:
    if x['level']<10 or x['entry'] not in(241808,241813,241816,241874,241872,241876): continue
    h=sorted(k[0] for k in x['hits'] if k[1]==1); cc=sorted(k[0] for k in x['cc'] if k[1]in ST)
    for p,q in zip(h,h[1:]):
        if q-p>8: continue
        c=[t for t in cc if p<t<min(q,p+2.0)]
        if c: g[round((q-p)*4)/4]+=1;n+=1
print(n,sorted((k,round(100*v/n)) for k,v in g.items()))
