"""press.py REFPKL OURPKL: pressed casts a minute (the reference's triggered casts taken out), attack power, idle time between global cooldown presses, pooled over parties"""
import pickle,sys,collections as C,statistics as st
R=pickle.load(open(sys.argv[1],'rb')); O=pickle.load(open(sys.argv[2],'rb')); a,b=1301.3,1397.6; ab=R['ab']
OFF={6552,23920,386208,386164,100,126664,107574,118038,52174,1766,195457,5277,2983,1966,13750,426586,1277933,381989,102543,5217,1297761,93985,106839,22812,61336,102547,58984,77764,1295132,1464000,31224,1856,97462,18499,260708,57934,1224098,1261867,185313,36554,5215,185311-0}
OFF-={260708,185311}
for A,nm,hid in ((4,'Tret',None),(5,'Saed',None),(2,'Tufl',None)):
    cs=[(t-a,e['abilityGameID'],e) for t,e in R['casts'] if e['type']=='cast' and e.get('sourceID')==A and a<=t<=b]
    P=[];bl=-9;lp=-9
    for t,s,e in cs:
        if s==446035: bl=t
        if s==12294 and not (e.get('classResources') or [{}])[0].get('cost') and t-bl<4.6: continue
        if s==185763:
            if t-lp<.45: continue
            lp=t
        if s in(126664,93985,426586,1300660): continue
        P.append((t,s))
    rc=C.Counter(s for t,s in P); L=b-a
    ap=[e['attackPower'] for t,s,e in cs if e.get('attackPower')]
    oc=C.Counter(); S=0; oap=[]; gaps=[]; per={}
    for p,v in O.items():
        rows=[r for r in v['rows'] if r[1]==nm]; dead=[r[0] for r in rows if r[3]=='died' and r[0]>0]; T=min(dead+[v['b']-v['a']]); S+=T
        q=[]
        for t,m,f,ty,d,x,y in rows:
            if f=='rotation' and ty in('cast_verified','cast_unverified'):
                rt=t-(d.get('read_ms')or 0)/1000
                if 0<=rt<=T: oc[int(d['spell'])]+=1; q.append((rt,int(d['spell'])))
            if ty=='white' and 0<=t<=T: oap.append(d['ap'])
        g=[t for t,s in q if s not in OFF]; gaps+= [y-x for x,y in zip(g,g[1:])]; per[p]=round(60*len(g)/T,1)
    g=[t for t,s in P if s not in OFF]; rg=[y-x for x,y in zip(g,g[1:])]
    print(f"\n{nm}: ap ref {st.median(ap):.0f} ({min(ap)}-{max(ap)}) ours {st.median(oap):.0f} ({min(oap):.0f}-{max(oap):.0f}); GCD presses/min ref {60*len(g)/L:.1f} ours {per}; gaps>1.5 s: ref {sum(x-1.1 for x in rg if x>1.5)/L*100:.1f}% ours {sum(x-1.1 for x in gaps if x>1.5)/S*100:.1f}% of the time")
    print('  ',' | '.join(f"{ab.get(s,s)[:20]} {s} {60*rc[s]/L:.1f}/{60*oc[s]/S:.1f}" for s in sorted(set(rc)|set(oc),key=lambda s:-max(rc[s]/L,oc[s]/S)) if max(rc[s]/L,oc[s]/S)*60>.55))
    H=lambda G,L:' '.join(f"{lo:.1f}-:{sum(lo<=x<hi for x in G)*60/L:.1f}n/{sum(x for x in G if lo<=x<hi)/L*100:.0f}%" for lo,hi in zip([0,.6,.75,.85,.95,1.05,1.15,1.25,1.5,2,3,4],[.6,.75,.85,.95,1.05,1.15,1.25,1.5,2,3,4,99]))
    print('   gaps ref ',H(rg,L)); print('   gaps ours',H(gaps,S))
