"""dives.py FILE.sqlite...: every Razor Dive (a train of bleed ticks of one Striker at one member, or a dive that did nothing) of the logs and of our keys up to
The Hoardmonger's first blow. Prints one row a set; `-v` one row a dive (tables/dives-*.txt)."""
import statistics as S
from base import *
ROLE=lambda K,g: K['members'][g][2]
SP={65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety',250:'Blood'}
def trains(K):
    by=C.defaultdict(list)
    for x in K['taken']:
        if x[4] in(BLEED,1238440): by[x[2],x[1]].append(x)
    out=[]
    for (u,g),v in by.items():
        cur=None
        for x in v:
            if cur and x[0]-cur['t'][-1]<=1.7 and len(cur['t'])<40: cur['t'].append(x[0]);cur['x'].append(x)
            else: cur=dict(u=u,g=g,t=[x[0]],x=[x]);out.append(cur)
    out.sort(key=lambda d:d['t'][0]);last={}
    for d in out:
        a,b=d['t'][0],d['t'][-1];d['prev']=last.get(d['u']);last[d['u']]=d['g'];d['a'],d['b']=a,b
        hp=[(p[0],p[3]/p[4]) for p in K['pos'].get(d['g'],()) if a-.5<=p[0]<=b+1.5 and p[4]]
        tk=[x for x in K['taken'] if x[1]==d['g'] and a<=x[0]<=b+1.5];hp+=[(x[0],x[8]/x[9]) for x in tk if x[9] and x[8] is not None and not (x[8]==0 and x[6] and not x[5])]
        d['low']=min((h for _,h in hp),default=1.);d['mx']=max((x[9] or 0 for x in d['x']),default=0) or max((p[4] for p in K['pos'].get(d['g'],())),default=0)
        d['own']=sum(x[5]+x[6] for x in d['x']);d['rem']=sum(x[5] for x in d['x']);d['un']=sum(x[7] for x in d['x']);d['oth']=sum(x[5]+x[6] for x in tk if x[4]!=BLEED)
        d['over']=[o for o in out if o is not d and o['g']==d['g'] and o['t'][0]<b and o['t'][-1]>a]
        d['bled']=any(o['t'][0]<a-.3 and o['t'][-1]>a for o in d['over'])
        d['dead']=any(g==d['g'] and a<=t<=b+2 for t,g in K['dead']);d['kill']=K['gone'].get(d['u'])
    return out
def near(K,g,t):
    return min(((abs(p[0]-t),p) for p in K['pos'].get(g,())),default=(99,None),key=lambda z:z[0])[1]
def row(name,L):
    T=[(K,d) for K in L for d in trains(K)];tr=[x for x in T if len(x[1]['t'])>1];q=lambda v,f=.5:sorted(v)[min(len(v)-1,int(f*len(v)))] if v else float('nan')
    st=[(K,u,l) for K in L for u,l in K['life'].items()];sec=sum(l[1]-l[0] for _,_,l in st)
    gaps=[];cross=[]
    for K in L:
        w=trains(K);by=C.defaultdict(list)
        for d in w: by[d['u']].append(d['a'])
        gaps+=[b-a for v in by.values() for a,b in zip(v,v[1:])];z=sorted(d['a'] for d in w);cross+=[b-a for a,b in zip(z,z[1:])]
    prev=[(K,d) for K,d in T if d['prev'] is not None]
    print(f"{name}: parties {len(L)} | Strikers a party {len(st)/len(L):.1f}, seconds in the fight each {q([l[1]-l[0] for _,_,l in st]):.0f} (p75 {q([l[1]-l[0] for _,_,l in st],.75):.0f}) | dives a party {len(T)/len(L):.1f}, a Striker {len(T)/len(st):.2f}, a Striker-minute {60*len(T)/sec:.2f}")
    print(f"   first dive after the Striker's first blow {q([min([d['a'] for d in trains(K) if d['u']==u],default=999)-l[0] for K,u,l in st]):.1f} s | same Striker again after {q(gaps,.1):.1f}/{q(gaps):.1f}/{q(gaps,.9):.1f} s | any next dive of the party after p10 {q(cross,.1):.1f}, median {q(cross):.1f}, share under 3.5 s {sum(c<3.5 for c in cross)/len(cross):.0%}")
    print("   at "+", ".join(f"{r} {sum(ROLE(K,d['g'])==r for K,d in T)/len(T):.0%}" for r in('tank','healer','dps'))+f" | same member as its dive before {sum(d['prev']==d['g'] for _,d in prev)/max(1,len(prev)):.0%} | at a member that bleeds {sum(d['bled'] for _,d in T)/len(T):.1%} | without a bleed {1-len(tr)/len(T):.0%}")
    print(f"   a bleed: ticks {S.mean(len(d['t']) for _,d in tr):.1f} (median {q([len(d['t']) for _,d in tr])}) | one tick before reductions, share of maximum health {q([d['un']/max(1,sum(1 for x in d['x'] if x[7]))/d['mx'] for _,d in tr if d['mx']]):.1%}, after them {q([d['own']/len(d['t'])/d['mx'] for _,d in tr if d['mx']]):.1%}, off health {q([d['rem']/len(d['t'])/d['mx'] for _,d in tr if d['mx']]):.1%} | whole bleed {S.mean(d['own']/d['mx'] for _,d in tr if d['mx']):.0%} of maximum, off health {S.mean(d['rem']/d['mx'] for _,d in tr if d['mx']):.0%}, other damage meanwhile {S.mean(d['oth']/d['mx'] for _,d in tr if d['mx']):.0%}")
    nt=[(K,d) for K,d in tr if ROLE(K,d['g'])!='tank']
    print(f"   lowest health during a bleed (no tank): median {q([d['low'] for _,d in nt]):.0%}, p10 {q([d['low'] for _,d in nt],.1):.0%}, worst {min(d['low'] for _,d in nt):.0%} | below 35 % {sum(d['low']<.35 for _,d in nt)/len(nt):.0%}, below 20 % {sum(d['low']<.2 for _,d in nt)/len(nt):.1%} | deaths during one {sum(d['dead'] for _,d in tr)}")
if __name__=='__main__':
    v='-v' in sys.argv;F=[a for a in sys.argv[1:] if a!='-v']
    A=[log(r) for r in RUNS if r not in('22759760','27702609')]
    sets=[('logs +20 to +22',[K for K in A if 20<=K['level']<=22]),('logs +23 to +25',[K for K in A if K['level']>=23])]
    for f in F:
        L=keys(f);sets.append((pathlib.Path(f).stem+' blood',[K for K in L if K['route']=='blood']));sets.append((pathlib.Path(f).stem+' log-22980036',[K for K in L if K['route']=='log-22980036']))
        L2=[K for K in L if K['route'] not in('blood','log-22980036')]
        if L2: print('other routes',f,C.Counter(K['route'] for K in L2),file=sys.stderr)
    for n,L in sets:
        if not L: continue
        row(n,L)
        if v:
            for K in L:
                for d in trains(K):
                    h=next(g for g in K['members'] if ROLE(K,g)=='healer');p,o,s=near(K,d['g'],d['a']),near(K,h,d['a']),near(K,d['u'] if isinstance(d['u'],str) else f"u{d['u']}",d['a']);sp=K['members'][d['g']][1]
                    dist=lambda a,b:f"{((a[1]-b[1])**2+(a[2]-b[2])**2)**.5:.0f}" if a and b else '?'
                    print(f"      {K['label']} {d['a']:.0f} s {SP.get(sp,sp)} ticks {len(d['t'])} own {d['own']/max(1,d['mx']):.0%} off health {d['rem']/max(1,d['mx']):.0%} other {d['oth']/max(1,d['mx']):.0%} low {d['low']:.0%} bled {int(d['bled'])} overlap {len(d['over'])} healer {dist(p,o)} yd striker {dist(p,s)} yd{' DEAD' if d['dead'] else ''}")
