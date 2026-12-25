from split import *
import statistics as st
P=sys.argv[1] if len(sys.argv)>1 else "/tmp/ng/nk.pk"; O=pickle.load(open(P,"rb"))
NF={("Mage-Arcane","23351536"):919,("Mage-Arcane","24460440"):528,("Rogue-Subtlety","23351536"):1584,("Rogue-Subtlety","24460440"):1057,("Rogue-Subtlety","24953478"):1278,("Warrior-Arms","23351536"):1038,("Warrior-Arms","24953478"):737}
SW=3
for run in("24460440","24953478","23351536"):
    R=refside(run); S=set(R['members'].values()); a=stack0(R['hits']); K=[o for o in O if set(o['members'].values())==S and stack0(o['hits']) is not None]
    print("\n#",run,"keys",[(o['label'],stack0(o['hits'])) for o in K])
    for rm,spec in sorted(R['members'].items(),key=lambda x:x[1]):
        f=lambda o,m,a:sum(h[3] for h in o['hits'] if h[1]==m and a<=h[0]<a+60)/6e4
        L=f(R,rm,a); v=[f(o,next(g for g,s in o['members'].items() if s==spec),stack0(o['hits'])) for o in K if stack0(o['hits']) is not None]
        n=NF.get((spec,run)); md=st.median(v)
        print(f"{spec:20} log {L:6.0f}  ours {[round(x) for x in v]} median {md:.0f} ratio {md/L:.2f} worst {min(v)/L:.2f}"+(f"  | i1903nf-window {n} change {100*(md/n-1):+.0f}%" if n else ""))
    for spec in("Warlock-Demonology","Shaman-Enhancement"):
        if spec not in S: continue
        rm=next(g for g,s in R['members'].items() if s==spec); N=R['names']
        def rows(o,m,a,lo=0,hi=60):
            T=defaultdict(list)
            for h in o['hits']:
                if h[1]==m and a+lo<=h[0]<a+hi: T[nm(h[2],N)].append(h)
            return T
        def swings(H):
            n=0;last=None
            for h in H:
                k=(h[2],h[7]); 
                if last is None or h[0]-last[0]>0.05 or k!=last[1] or h[5] in last[2]: n+=1; last=[h[0],k,{h[5]}]
                else: last[2].add(h[5])
            return n
        def stat(L):
            H=[h for x in L for h in x]; nc=[h[3] for h in H if not h[6]]
            return sum(h[3] for h in H)/len(L)/6e4, len(H)/len(L), (sum(nc)/len(nc)/1e3 if nc else 0), len(H)/max(1,sum(swings(x) for x in L)),100*sum(h[6] for h in H)/max(1,len(H))
        L=rows(R,rm,a); W=rows(R,rm,0,-20,900); T=[rows(o,next(g for g,s in o['members'].items() if s==spec),stack0(o['hits'])) for o in K]
        tl=sum(h[3] for x in L.values() for h in x)/6e4; to=sum(h[3] for t in T for x in t.values() for h in x)/6e4/len(T)
        print(f"\n{spec}: {'spell':26} log k/s hits nc tgt cr | whole log nc tgt | ours k/s hits nc tgt cr | nc/log tgt/log")
        for k in sorted(set(L)|{x for t in T for x in t},key=lambda k:-sum(h[3] for t in T for h in t.get(k,[]))):
            l=stat([L.get(k,[])]); w=stat([W.get(k,[])]); o=stat([t.get(k,[]) for t in T])
            if max(l[0]/tl,o[0]/to)<.02: continue
            b=l if l[1]>=5 else w; big=max(l[0]/tl,o[0]/to)>=.05
            q=lambda x,y:x/y if y else 0
            r1,r2=q(o[2],b[2]),q(o[3],b[3]); bad=big and not(.67<=r1<=1.5 and .67<=r2<=1.5)
            print(f"{k[:30]:32} {l[0]:6.1f}{l[1]:6.0f}{l[2]:7.1f}{l[3]:5.1f}{l[4]:4.0f} |{w[2]:7.1f}{w[3]:5.1f} |{o[0]:6.1f}{o[1]:6.0f}{o[2]:7.1f}{o[3]:5.1f}{o[4]:4.0f} | {r1:.2f} {r2:.2f} {'OUT' if bad else ('ok' if big else '')}")
