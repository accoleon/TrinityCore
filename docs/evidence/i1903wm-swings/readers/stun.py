"""stun.py LOGJSON...: per creature and stun (apply to remove of a stunning aura): seconds since its last swing at the apply, stun length, seconds from the end to its first swing; and per stun of 4+ creatures how many swing within 100 ms of one another in the second after the end."""
import sys,json,collections,statistics as st,bisect
S={132168:'Shockwave',132169:'Storm Bolt',118905:'Capacitor',408:'Kidney',1833:'Cheap Shot',119381:'Leg Sweep',179057:'Chaos Nova',853:'Hammer',5211:'Mighty Bash',20549:'War Stomp',99:'Incap Roar',207167:'Blinding Sleet',30283:'Shadowfury',211881:'Fel Eruption',2094:'Blind',427773:'Blind',5246:'Shout',118345:'Pulverize',77505:'Earthquake'}
D=collections.defaultdict(list); grp=[]
for f in sys.argv[1:]:
    K=json.load(open(f)); sw=collections.defaultdict(list)
    for h in K['hits']:
        if h[3]==1: sw[h[2]].append(h[0])
    op={}; per=collections.defaultdict(list)
    dead={x[2]:x[0] for x in K['edied']}
    for t,ty,un,a,n in K['cc']:
        if a not in S: continue
        if ty=='applydebuff': op[un,a]=t
        elif ty=='removedebuff' and (un,a) in op:
            b=op.pop((un,a)); per[un].append((b,t,a))
    ends=collections.defaultdict(list)
    for un,v in per.items():
        s=sw.get(un,[])
        for b,e,a in v:
            if any(x!=(b,e,a) and x[0]<e+3 and x[1]>b-3 for x in v): continue
            i=bisect.bisect_left(s,b); j=bisect.bisect_left(s,e)
            during=j-i; last=b-s[i-1] if i else None; first=s[j]-e if j<len(s) else None
            if dead.get(un,1e9)<e+.05: continue
            D[S[a]].append((last,e-b,first,during)); ends[a,round(e,1)].append((un,first))
    for (a,e),v in ends.items():
        x=sorted(f for _,f in v if f is not None and f<2.5)
        if len(x)>=4: grp.append((S[a],K['key'],K['level'],e,len(v),max(sum(1 for y in x if 0<=y-z<=.1) for z in x),[round(y,2) for y in x]))
for n,v in sorted(D.items(),key=lambda x:-len(x[1])):
    g=[x for x in v if x[0] is not None and x[2] is not None and x[0]<2.6 and x[2]<4.5]
    print(f"{n}: n {len(v)}, swinging before and after {len(g)}, length median {st.median(x[1] for x in v):.2f}, swings during {sum(x[3] for x in v)}")
    if len(g)<5: continue
    H=collections.Counter(min(3,int(x[2]*4)/4) for x in g); print("   end to first swing:",{k:c for k,c in sorted(H.items())})
    for lo,hi in ((0,.5),(.5,1),(1,1.5),(1.5,2.0),(2,2.6)):
        w=[x for x in g if lo<=x[0]<hi]
        if w: print(f"   last swing {lo}-{hi} s before the stun: n {len(w)} first swing after the end median {st.median(x[2] for x in w):.2f} p25 {sorted(x[2] for x in w)[len(w)//4]:.2f} p75 {sorted(x[2] for x in w)[3*len(w)//4]:.2f} | last swing to first swing less the stun {st.median(x[0]+x[2] for x in w):.2f}")
print(len(grp)); 
for g in sorted(grp,key=lambda x:-x[5])[:45]: print(g)
