"""The factors of a dealer's damage a second in seconds with 10 and more enemies struck by the party."""
from common import *
import sys,math
WANT=sys.argv[1] if len(sys.argv)>1 else 'crowd'     # crowd | first34 | first60
def run(side):
    acc=C.defaultdict(lambda:C.Counter()); per=C.defaultdict(list)
    for s in side:
        h,big,W=crowd(s)
        if not W: continue
        if WANT.startswith('first'): a=W[0][0]; S=set(range(a,a+int(WANT[5:])))
        else: S={q for a,b in W for q in range(a,b) if q in big}
        en=st.mean(len(h.get(q,())) for q in S)
        for p,sp in s['who'].items():
            if sp not in SPECS: continue
            A=C.Counter(); direct=set(); 
            for r in s['D']:
                if r[1]==p and not r[5] : direct.add(round(r[0]*2)/2)
            live={q for q in S if alive(s,p,q+.5)}
            # in reach: a swing or a direct strike within 1.25 s
            reach={q for q in live if any((q+.5+o/2) in direct for o in range(-2,3))}
            A['sec']=len(S); A['live']=len(live); A['reach']=len(reach); A['en']=en*len(S)
            for r in s['D']:
                if r[1]!=p or int(r[0]) not in S: continue
                A['dmg']+=r[4]
                if r[6]: A['white']+=r[4]
                elif r[5]: A['ticks']+=1; A['tickdmg']+=r[4]
                else: A['hits']+=1; A['hitdmg']+=r[4]
            for c in s['P']:
                if c[1]==p and int(c[0]) in live and c[3] not in OFF: A['cast']+=1
            acc[sp].update(A); per[sp].append((s['name'],s['level'],A))
    return acc,per
a,pa=run(refs()); b,pb=run(ours()); a24,_=run(refs(24) if 0 else (r for r in refs() if r['level']==24))
f=lambda A:dict(dps=A['dmg']/A['sec']/1e3,live=A['live']/A['sec'],reach=A['reach']/A['live'],casts=60*A['cast']/A['reach'],hpc=(A['hits']+A['ticks'])/A['cast'],perhit=A['dmg']/(A['hits']+A['ticks'])/1e3,enemies=A['en']/A['sec'],dmgcast=A['dmg']/A['cast']/1e3)
for sp in SPECS:
    x,y,z=f(a24[sp]),f(a[sp]),f(b[sp])
    print('==',sp,WANT,'seconds: +24',a24[sp]['sec'],'all refs',a[sp]['sec'],'ours',b[sp]['sec'])
    for k in x: print('   %-8s +24 %8.2f  refs %8.2f  ours %8.2f   ours/+24 %.2f  ours/refs %.2f'%(k,x[k],y[k],z[k],z[k]/x[k],z[k]/y[k]))
    print('   per party:',' '.join('%s %.0fk l%.2f r%.2f c%.0f'%(n,*(lambda q:(q['dps'],q['live'],q['reach'],q['casts']))(f(A))) for n,l,A in pa[sp]+pb[sp] if A['cast'] and A['reach']))
