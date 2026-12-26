"""core.py FILE.sqlite...: Razor Dive 1238439 and Feast of Misery 1238725 in key seconds 0 to 230, the logs at +18 and above beside ours: whom they strike, how often one member bears both, the hits' interval, size and count."""
from hunger import *
FE=1238725;q=lambda v,f=.5: sorted(v)[min(len(v)-1,int(f*len(v)))] if v else float('nan')
def feasts(K):
    by=C.defaultdict(list)
    for x in K['taken']:
        if x[4]==FE and 0<=x[0]<=HI: by[x[2],x[1]].append(x)
    out=[]
    for (u,g),v in by.items():
        cur=None
        for x in v:
            if cur and x[0]-cur[-1][0]<=1.7: cur.append(x)
            else: cur=[x];out.append((u,g,cur))
    return out
def row(n,L):
    f=[];dv=[];iv=[];ti=[];sz=[];un=[];both=0;bs=[];hit=C.Counter();per=[];gap=[];nd=0;alive=0;di=[];dt=[];du=[];ds=[];nt=0;dn=0;dead=0;conc=[];six=[];rep=[]
    for K in L:
        F=feasts(K);D=[d for d in trains(K) if 0<=d['a']<=HI and len(d['t'])>1];role=lambda g:K['members'][g][2]
        dead+=sum(t<=HI for t,_ in K['dead'])
        cs=C.defaultdict(list)
        for u,g,v in F: cs[u].append((v[0][0],g))
        for u,v in cs.items():
            v.sort();c=[]
            for t,g in v:
                if c and t-c[-1][0]<4: c[-1][1].add(g)
                else: c.append((t,{g}))
            per+=[len(s) for _,s in c];gap+=[b[0]-a[0] for a,b in zip(c,c[1:])]
        for u,g,v in F:
            nt+=1;hit[role(g)]+=1;ti.append(len(v));iv+=[b[0]-a[0] for a,b in zip(v,v[1:])];sz+=[(x[5]+x[6])/x[9] for x in v if x[9]];un+=[x[7]/x[9] for x in v if x[9] and x[7]]
            if role(g)!='tank':
                o=sum(any(d['a']-.1<=x[0]<=d['b']+.1 for d in D if d['g']==g) for x in v);both+=o>0;bs.append(o);alive+=1
        for d in D:
            dn+=1;hit['dive '+role(d['g'])]+=1;dt.append(len(d['t']));di+=[b-a for a,b in zip(d['t'],d['t'][1:])];ds+=[(x[5]+x[6])/x[9] for x in d['x'] if x[9]];du+=[x[7]/x[9] for x in d['x'] if x[9] and x[7]]
        for s in range(0,HI): 
            c=sum(d['a']<=s<=d['b'] for d in D)
            if c: conc.append(c)
        for g in K['members']:
            if role(g)=='tank': continue
            z=[(x[0],(x[5])/x[9]) for x in K['taken'] if x[1]==g and x[9] and x[4] in(FE,BLEED) and 0<=x[0]<=HI];z.sort()
            six.append(max((sum(a for t,a in z if s<=t<s+6) for s,_ in z),default=0))
    N=len(L)
    print(f"{n}: parties {N}, deaths to second {HI}: {dead}\n   Feast: members struck a cast {q(per)} (mean {sum(per)/len(per):.1f}), again after {q(gap,.1):.1f}/{q(gap):.1f}/{q(gap,.9):.1f} s, casts a party {len(per)/N:.1f}, hits a member {q(ti)} (mean {sum(ti)/len(ti):.1f}), interval {q(iv):.2f} s, hit before reductions {q(un):.1%} of maximum, taken {q(sz):.1%} (p90 {q(sz,.9):.0%})"
      f"\n   Dive: a party {dn/N:.1f}, hits {q(dt)} (mean {sum(dt)/len(dt):.1f}), interval {q(di):.2f} s, before reductions {q(du):.1%}, taken {q(ds):.1%} (p90 {q(ds,.9):.0%}), at tank {hit['dive tank']/dn:.0%} healer {hit['dive healer']/dn:.0%} dps {hit['dive dps']/dn:.0%}; bleeding at once: mean {sum(conc)/len(conc):.2f}, seconds a party with 2 {sum(c==2 for c in conc)/N:.0f}, 3+ {sum(c>2 for c in conc)/N:.0f}"
      f"\n   both: a member (no tank) under a Feast bleeds from a Dive too {both/alive:.0%} (ticks both {sum(bs)/alive:.2f} a Feast), a party {both/N:.1f} | largest loss to the two in 6 s, share of maximum: median {q(six):.0%} p75 {q(six,.75):.0%} p90 {q(six,.9):.0%} max {max(six):.0%}")
if __name__=='__main__':
    L=[log(r) for r in RUNS if r not in('22759760','27702609')]
    row('logs +18 and above',[K for K in L if K['level']>=18]);row('logs +20 to +22',[K for K in L if 20<=K['level']<=22])
    for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
