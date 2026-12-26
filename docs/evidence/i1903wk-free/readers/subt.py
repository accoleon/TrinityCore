"""subt.py SPEC SET...: one specialization in the first 60 s of the Avatar's fight by 5 s: k/s of its largest abilities, seconds of its cooldown casts, yards to the pack's middle; logs beside ours."""
import sys,math
from ev import *
from sec import at
SPN={'250':'DeathKnight-Blood','65':'Paladin-Holy','71':'Warrior-Arms','262':'Shaman-Elemental','261':'Rogue-Subtlety'};names={}
sp=lambda S,g:SPN.get(str(S['members'][g][1]),str(S['members'][g][1]))
nm=lambda s:names.get(s,s)
spec=sys.argv[1];L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[2:] for S in base.keys(d)]
[names.update({int(k):v for k,v in S['names'].items()}) for _,S in L]
CD={'Rogue-Subtlety':('Shadow Dance','Shadow Blades','Secret Technique',"Goremaw's Bite",'Coup de Grace','Symbols of Death'),'Warrior-Arms':('Bladestorm','Avatar','Colossus Smash','Sweeping Strikes'),'Shaman-Elemental':('Stormkeeper','Ascendance','Ancestral Swiftness','Fire Elemental')}[spec]
for lab,X in(('logs +20..22',[x for x in L if int(x[0][-2:])<=22]),('logs all',L),('ours',O)):
    A=C.defaultdict(lambda:[0]*12);n=0;cd=C.defaultdict(list);D=[[] for _ in range(12)]
    for name,S in X:
        lo,hi,end=fight(S)
        for g in S['members']:
            if sp(S,g)!=spec: continue
            n+=1
            for r in S['dealt']:
                b=int((r[0]-lo)//5)
                if r[1]==g and 0<=b<12: A[nm(r[4])][b]+=r[5]/5e3
            if S.get('casts'): cs=[(t,nm(s)) for t,c,s,_ in S['casts'] if c==g]
            else: cs=[(t,nm(int(str(p.get('spell') or 0).split('>')[-1].strip(' )').split(' ')[0] or 0))) for t,c,f,ty,p in S['ev'] if c==g and f in('rotation','cooldown') and ty=='cast']
            seen=set()
            for t,s in cs:
                if s in CD and -40<=t-lo<=60 and (s,round(t/2)) not in seen: seen|={(s,round(t/2)),(s,round(t/2)+1)};cd[s].append(round(t-lo))
            for b in range(12):
                t=lo+b*5+2.5;first=S.setdefault('_f',{});
                if not first:
                    for r in S['dealt']:
                        if r[5]>0: x=first.get(r[2]);first[r[2]]=(x[0] if x else r[0],r[0])
                P=[p for p in(at(S,u,t) for u,(a,z) in first.items() if a<=t<=z) if p];p=at(S,g,t)
                if P and p: D[b].append(math.dist(p,(st.median(q[0] for q in P),st.median(q[1] for q in P))))
    print(lab,n);print('   %-32s'%'yards to the middle',' '.join('%5.1f'%st.mean(d) if d else '-' for d in D))
    for k,v in sorted(A.items(),key=lambda x:-sum(x[1]))[:9]: print('   %-32s'%str(k),' '.join('%5.0f'%(x/n) for x in v))
    for k,v in cd.items(): print('     cast',k,'a player',round(len(v)/n,1),C.Counter(10*(x//10) for x in v).most_common(10))
