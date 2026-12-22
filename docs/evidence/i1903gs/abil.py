"""Damage a second by ability, presses a minute, hits a press, creatures an area hit, k a hit. abil.py SPEC WINDOW(s) [lo]"""
from common import *
import sys
sp=sys.argv[1]; N=int(sys.argv[2]) ; 
def run(side):
    A=C.defaultdict(C.Counter); sec=0; P=C.Counter()
    for s in side:
        h,big,W=crowd(s)
        if not W: continue
        S=set(range(W[0][0],W[0][0]+N)) if N else {q for a,b in W for q in range(a,b) if q in big}
        for p,q in s['who'].items():
            if q!=sp: continue
            L={x for x in S if alive(s,p,x+.5)}; sec+=len(L)
            for r in s['D']:
                if r[1]==p and int(r[0]) in L:
                    k=(name.get(r[2]) or str(r[2]))+(' tick' if r[5] else '') if not r[6] else 'Melee'
                    if k.startswith('Melee') or r[2] in(0,1): k='Melee'
                    A[k]['d']+=r[4]; A[k]['n']+=1
            for c in s['P']:
                if c[1]==p and int(c[0]) in L: P[c[3]]+=1
    return A,sec,P
nm=R[[x for x in R if R[x]['level']==24][0]]['names']
for k,v in {**{a:b for r in R.values() for a,b in r['names'].items()}}.items(): name.setdefault(k,v)
a,sa,pa=run(r for r in refs() if r['level']==24); b,sb,pb=run(ours()); 
print(sp,'first %d s'%N if N else 'crowd','living seconds',sa,sb)
print('%-30s %7s %7s %7s | %6s %6s | %6s %6s'%('ability','ref k/s','ours','diff','hit/m','ours','k/hit','ours'))
for k in sorted(set(a)|set(b),key=lambda k:-abs(a[k]['d']/sa-b[k]['d']/sb))[:26]:
    x,y=a[k],b[k]; print('%-30s %7.0f %7.0f %+7.0f | %6.1f %6.1f | %6.1f %6.1f'%(k[:30],x['d']/sa/1e3,y['d']/sb/1e3,(y['d']/sb-x['d']/sa)/1e3,60*x['n']/sa,60*y['n']/sb,x['d']/max(1,x['n'])/1e3,y['d']/max(1,y['n'])/1e3))
print('presses/min:',', '.join('%s %.1f/%.1f'%(k,60*pa[k]/sa,60*pb[k]/sb) for k in sorted(set(pa)|set(pb),key=lambda k:-pa[k]/sa-pb[k]/sb)[:34]))
