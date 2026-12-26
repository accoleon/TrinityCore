"""unstruck.py FILE.sqlite... [-v]: the first two gathers, both sides: melee swings of creatures the tank has not damaged yet at the healer and the dealers, per gather: count, damage as share of the victim's
maximum health, creatures at once (1 s), seconds from the swing to the tank's first damage on the creature, and what the member struck did to that creature before."""
from hunger import *
def end2(K):
    """second at which the second gather is cleared: ours by the pull rows, the logs by the first 5 s without a blow after second 110."""
    if 'ev' in K:
        e=next((t for t,g,f,ty,d in K['ev'] if f=='pull' and ty=='pull' and d.get('result')=='cleared' and (d.get('pull_n') or 0)>=2 and t>130),None);return e or HI
    T=sorted(x[0] for x in K['taken']+K['dealt'] if x[3]);
    for a,b in zip(T,T[1:]):
        if a>110 and b-a>5: return a
    return min(HI,K['end'])
tankof=lambda K:next((g for g in K['members'] if K['members'][g][2]=='tank'),None)
def first(K):
    tk=tankof(K);F={};A=C.defaultdict(dict)
    for t,g,u,e,sp,am in sorted(K['dealt'],key=lambda x:x[0]):
        if am<=0: continue
        if g==tk: F.setdefault(u,t)
        A[u].setdefault(g,(t,sp))
    return F,A
def unstruck(K):
    hi=end2(K);F,A=first(K);o=[]
    for x in K['taken']:
        r=K['members'][x[1]][2]
        if x[4]==0 and x[3] and 0<=x[0]<=hi and r!='tank' and x[0]<F.get(x[2],9e9): o.append((x[0],r,x[1],x[2],x[3],(x[5]+x[6])/(x[9] or 1e6),F.get(x[2],None),A[x[2]].get(x[1])))
    return o,hi
def row(n,L,v=False):
    c=C.Counter();dm=C.Counter();n1=C.Counter();w=[];per=[];once=[];ent=C.Counter();why=C.Counter();al=C.Counter()
    for K in L:
        o,hi=unstruck(K);k=0
        for x in K['taken']:
            if x[4]==0 and x[3] and 0<=x[0]<=hi: al[K['members'][x[1]][2]]+=1
        seen=set()
        for t,r,g,u,e,s,f,a in o:
            c[r]+=1;dm[r]+=s;ent[(r,K['unit'][u][1])]+=1
            once.append(len({y[3] for y in o if y[2]==g and t-1<=y[0]<=t}))
            if (u,g) not in seen:
                seen.add((u,g));n1[r]+=1;w.append(f-t if f else 99);why[(r,'its own damage before' if a and a[0]<t else 'none of its damage')]+=1
            if v: print('   ',K['label'],f'{t:.1f}',r,SP.get(K['members'][g][1],K['members'][g][1]),K['unit'][u][1],f'{s:.0%}',f"tank's first {f-t if f else 99:.1f} s later",a and (round(a[0]-t,1),a[1]))
        per.append(len(o))
    N=2*len(L)
    print(f"{n}: {len(L)} plays | swings of unstruck creatures a gather: healer {c['healer']/N:.2f}, dealers {c['dps']/N:.2f} (plays with one: {sum(p>0 for p in per)}; most {max(per)}) | damage a gather in maximum healths: healer {dm['healer']/N:.2f}, dealers {dm['dps']/N:.2f} | creature-member pairs a gather: healer {n1['healer']/N:.2f}, dealers {n1['dps']/N:.2f} | tank's first blow after the first swing: median {q(w):.1f} p90 {q(w,.9):.1f} s | at once: 1: {sum(x==1 for x in once)}, 2: {sum(x==2 for x in once)}, 3+: {sum(x>2 for x in once)} | "+', '.join(f'{k[0]}/{k[1]} {v}' for k,v in why.most_common())+' | '+', '.join(f'{k[0]}<{k[1]} {v/N:.2f}' for k,v in ent.most_common(8))+f" | all swings a gather: tank {al['tank']/N:.0f} healer {al['healer']/N:.2f} dealers {al['dps']/N:.2f}")
    return per
if __name__=='__main__':
    v='-v' in sys.argv;F=[a for a in sys.argv[1:] if a!='-v']
    L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
    if v: print([(K['label'],round(end2(K))) for K in L])
    row('logs +18 and above',L,v)
    row('logs +20 to +22',[K for K in L if K['level']<=22 and K['level']>=20])
    for f in F: row(pathlib.Path(f).stem,keys(f),v)
