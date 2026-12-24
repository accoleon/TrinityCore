import sys; ARG=['49998']; sys.path.insert(0,'/tmp/ck/r')
exec(open('/tmp/ck/r/ess.py').read().split("def table(")[0].split("sys.path.insert(0,'/tmp/ck/r')")[1])
from collections import Counter
sp=m.Spells(r.master()[1]); n=Counter();h=Counter()
R={206930,433895,43265,195292,195182}
T=reft(374585); on=[e['timestamp'] for e in BUF if e['abilityGameID']==374585 and e['type']!='removebuff']
for e in r.events('Casts','Friendlies'):
    if e.get('sourceID')==a and e['type']=='cast' and e['abilityGameID'] in R:
        t=e['timestamp']; c=[x.get('cost') for x in e.get('classResources') or [] if x['type']==5]
        for k in((sp.name(e['abilityGameID']),'paid' if c and c[0] else 'no cost shown'),('all','paid' if c and c[0] else 'no cost shown')):
            n[k]+=1; h[k]+=any(-60<=o-t<=250 for o in on)
for k in sorted(n): print(k,n[k],round(h[k]/n[k],3))
