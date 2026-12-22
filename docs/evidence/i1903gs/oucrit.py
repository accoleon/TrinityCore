"""Outlaw critical share of direct area hits second by second after the stand forms, each reference run and each of ours."""
from common import *
def rowsof(s,our,p):
    if our: return [(t,d['crit']) for t,g,f,x,y,d in s['raw']['rows'] if g==p and f=='damage.done' and d['target_entry'] and d['kind']!='periodic' and d['spell']!=22482 and alive(s,p,t)]
    return [(t,h_==2) for t,q,a,k,am,tk,h_,pet in s['raw']['damage'] if q==p and am>0 and not tk and a!=22482]
for lab,side,our in (('ref',[r for r in refs()],0),('ours',list(ours()),1)):
    for s in side:
        h,big,W=crowd(s)
        if not W: continue
        t0=W[0][0]
        for p in [q for q,v in s['who'].items() if v=='Outlaw']:
            R=rowsof(s,our,p); o=[]
            for a in range(-10,60,10):
                z=[c for t,c in R if t0+a<=t<t0+a+10]
                o.append('%3.0f(%4d)'%(100*sum(z)/len(z),len(z)) if z else '   -     ')
            print(lab,s.get('level','24'),s.get('name',''),' '.join(o))
