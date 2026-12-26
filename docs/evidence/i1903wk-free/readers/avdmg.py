"""avdmg.py SET...: damage while the Avatar of Determination lives, our parties beside the logs, by specialization and ability: M/s, hits a second, distinct targets a cast stamp, damage a hit, casts a minute,
and the seconds each damage dealer strikes nothing (no own damage row in the second), split by what the party does then."""
import sys
from ev import *
L=[(f"log{r}+{RUNS[r][0]}",base.log(r)) for r in RUNS];O=[(d+S['label'],S) for d in sys.argv[1:] for S in base.keys(d)]
SPN={'250':'DeathKnight-Blood','65':'Paladin-Holy','71':'Warrior-Arms','262':'Shaman-Elemental','261':'Rogue-Subtlety'}
sp=lambda S,g:SPN.get(str(S['members'][g][1]),str(S['members'][g][1]))
names={};[names.update({int(k):v for k,v in S['names'].items()}) for _,S in L if S['names']]
def nm(s): return names.get(s,s)
def side(X):
    A=C.defaultdict(lambda:[0,0,0,0.0]);tot=C.Counter();sec=C.Counter();idle=C.defaultdict(list);cr=[];cast=C.defaultdict(C.Counter);who=[]
    for n,S in X:
        lo,hi,end=fight(S);w=hi-lo;D=[r for r in S['dealt'] if lo<=r[0]<=hi and r[5]>0]
        stamps=C.defaultdict(set)
        for t,g,u,e,s,a in D:
            k=(sp(S,g),nm(s));x=A[k];x[0]+=a;x[1]+=1;stamps[(g,s,round(t*5))].add(u);tot[sp(S,g)]+=a
        for (g,s,t),us in stamps.items(): x=A[(sp(S,g),nm(s))];x[2]+=1;x[3]+=len(us)
        for g in S['members']:
            sec[sp(S,g)]+=w;act={int(r[0]-lo) for r in D if r[1]==g};idle[sp(S,g)].append(1-len(act)/max(1,int(w)))
        first={};last={}
        for r in S['dealt']: first.setdefault(r[2],r[0]);last[r[2]]=r[0]
        cr.append(st.mean(sum(1 for u in first if first[u]<=lo+x<=last[u]) for x in range(int(w))))
        if S.get('casts'):
            for t,g,s,_ in S['casts']:
                if lo<=t<=hi: cast[sp(S,g)][str(nm(s))]+=1
        else:
            for t,g,f,ty,p in S['ev']:
                if f=='rotation' and ty=='cast' and lo<=t<=hi and g in S['members']: cast[sp(S,g)][str(nm(int(str(p.get('spell') or 0).split('>')[-1].strip(' )') .split(' ')[0] or 0)))]+=1
        who.append((n,round(sum(r[5] for r in D)/w/1e6,2),round(w),round(cr[-1],1)))
    return A,tot,sec,idle,cr,cast,who
if __name__=='__main__':
    a=side(L);b=side(O)
    lo20=side([x for x in L if int(x[0][-2:])<=22])
    for q,x in(('logs',a),('logs +20 to +22',lo20),('ours',b)):
        n=len(x[6]);print(q,n,'party M/s mean %.2f median %.2f'%(st.mean(v[1] for v in x[6]),st.median(v[1] for v in x[6])),'creatures %.1f'%st.mean(x[4]),'life %.0f'%st.mean(v[2] for v in x[6]))
        if q!='logs +20 to +22': print('   ',x[6])
        print('    by spec M/s a player, share of seconds without damage:',{k:(round(x[1][k]/x[2][k]/1e6,3),round(st.mean(x[3][k]),2),len(x[3][k])) for k in sorted(x[1],key=lambda k:-x[1][k]/x[2][k])})
    for s in('Rogue-Subtlety','Warrior-Arms','Shaman-Elemental','Paladin-Holy','tank'):
        pick=(lambda x:[k for k in x[0] if k[0]==s]) if s!='tank' else (lambda x:[k for k in x[0] if k[0] in('DeathKnight-Blood',)])
        if s=='tank': s='DeathKnight-Blood'
        if not a[2][s]: print(s,'not in the logs');continue
        print('==',s,'k a second a player | casts a minute | hits a stamp | k a hit || ours')
        ks=sorted({k[1] for k in pick(a)}|{k[1] for k in pick(b)},key=lambda k:-max(a[0][(s,k)][0]/a[2][s],b[0][(s,k)][0]/b[2][s]))[:18]
        for k in ks:
            f=lambda x:'%7.0f %6.1f %5.1f %6.0f'%(x[0][(s,k)][0]/x[2][s]/1e3,x[5][s][str(k)]*60/x[2][s],x[0][(s,k)][3]/max(1,x[0][(s,k)][2]),x[0][(s,k)][0]/max(1,x[0][(s,k)][1])/1e3)
            print('  %-34s'%str(k)[:34],f(a),'||',f(b))
        print('   casts not above, logs',{k:round(v*60/a[2][s],1) for k,v in a[5][s].most_common(22) if k not in ks},'ours',{k:round(v*60/b[2][s],1) for k,v in b[5][s].most_common(22) if k not in ks})
