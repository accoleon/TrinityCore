"""elecasts.py SET...: the Elemental Shaman from 20 s before to 45 s after the Avatar's first blow: its casts a player by 5 s, logs beside ours; then why ours casts nothing (idle gaps, refused casts) and its walks."""
import sys
from ev import *
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)];N={}
[N.update({int(k):v for k,v in S['names'].items()}) for _,S in L]
num=lambda p:int(str(p.get('spell') or 0).split('>')[-1].strip(' )').split(' ')[0] or 0)
for lab,X in(('logs',L),('ours',O)):
    A=C.defaultdict(C.Counter);n=0;E=C.defaultdict(C.Counter)
    for name,S in X:
        lo,hi,end=fight(S)
        for g,m in S['members'].items():
            if str(m[1]) not in('262','Shaman-Elemental'): continue
            n+=1
            cs=[(t,s) for t,c,s,_ in S['casts'] if c==g] if S.get('casts') else [(t,num(p)) for t,c,f,ty,p in S['ev'] if c==g and f=='rotation' and ty=='cast_verified']
            for t,s in cs:
                if -20<=t-lo<45: A[N.get(s,s)][int((t-lo)//5)]+=1
            for x in S.get('ev',()):
                if x[1]==g and -20<=x[0]-lo<45: E[(x[2],x[3],str(x[4].get('reason') or x[4].get('what') or x[4].get('why') or x[4].get('result') or ''))][int((x[0]-lo)//5)]+=1
    print(lab,n,'casts a player by 5 s from -20')
    for k,v in sorted(A.items(),key=lambda x:-sum(x[1].values()))[:14]: print('   %-26s'%str(k),' '.join('%4.1f'%(v[b]/n) for b in range(-4,9)))
    print('   %-26s'%'all',' '.join('%4.1f'%(sum(v[b] for v in A.values())/n) for b in range(-4,9)))
    for k,v in sorted(E.items(),key=lambda x:-sum(x[1].values()))[:45]: print('      ev %-62s'%str(k),' '.join('%4.1f'%(v[b]/n) for b in range(-4,9)))
