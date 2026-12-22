"""Each Bear Form in the clean part of a stand: health at the press, damage taken in the 2 s after as a share of maximum health, and the presses after it."""
from common import *; from clean import window
from budget import HARM
for s in ours():
    w=window(s)
    if not w: continue
    p=[q for q,v in s['who'].items() if v=='Feral'][0]; T=[(r[0],r[5]) for r in s['raw']['rows'] if r[1]==p and r[2]=='damage.taken' and r[5].get('max_hp')]
    q=[c for c in s['P'] if c[1]==p]
    for i,c in enumerate(q):
        if c[3] in('Bear Form','Soothe') and w[0]<=c[0]<w[1]+3:
            b=[d for t,d in T if t<=c[0]]; hp=b[-1]['hp']/b[-1]['max_hp'] if b else 1; mx=b[-1]['max_hp'] if b else 1
            L=[(round(t-c[0],1),str(d.get('spell')),d['source'][:10],round(100*d['damage']/mx)) for t,d in T if c[0]<t<c[0]+2.5]
            print(s['name'],'+%.1f'%(c[0]-w[0]),c[3],'hp %.0f%%'%(100*hp),'taken 2.5 s %d%%'%sum(x[3] for x in L),[x for x in L if x[3]>=8][:5],'then',' > '.join('%s %.1f'%(z[3],z[0]-c[0]) for z in q[i+1:i+4]))
