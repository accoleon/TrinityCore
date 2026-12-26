"""hands.py FILE.sqlite...: the target orders on the second gather's first effigy: how many keys a melee dealer joined, seconds after the summon, and its share of the damage; the time the priority order had to wait."""
from hunger import *
for p in sys.argv[1:]:
    m=[];r=[];n=0;late=0
    for K in keys(p):
        E=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2]
        if not E: continue
        n+=1;e=E[0];o=[(t-e[0],SP.get(K['members'][g][1])) for t,g,f,ty,d in K['ev'] if e[0]-.5<=t<=e[2] and f=='controller' and ty=='order' and d.get('kind')=='target' and d.get('state')=='issued' and d.get('target_entry')==245567 and g in K['members']]
        a=min((t for t,s in o if s=='Elemental'),default=None);b=min((t for t,s in o if s in('Arms','Subtlety')),default=None)
        if a is not None: r.append(a);late+=a>5
        if b is not None: m.append(b)
    print(p,'effigies',n,'| Elemental ordered in',len(r),'median',round(q(r),1),'p90',round(q(r,.9),1),'later than 5 s',late,'| a melee dealer in',len(m),'median',round(q(m),1),'p90',round(q(m,.9),1))
