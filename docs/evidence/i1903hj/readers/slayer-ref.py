"""references: Slayer's Strike after each ability, Sudden Death gains, per Arms log"""
import pickle,collections as Co,bisect
R=pickle.load(open('refa.pkl','rb'))
for x,r in R.items():
    g=[a for a,i in r['players'].items() if i['spec'].endswith('Arms')]
    if not g: continue
    g=g[0]; N=r['names']
    A=sorted((t,w,st) for t,ty,w,sp,src,tg,st in r['auras'] if sp==52437 and tg==g and ty=='Buffs')
    cov=[]  # covered spans from any friendly buff event on player
    T=sorted(t for t,ty,w,sp,src,tg,st in r['auras'] if ty=='Buffs' and tg==g)
    for t in T:
        if cov and t-cov[-1][1]<8: cov[-1][1]=t
        else: cov.append([t,t])
    ins=lambda t:any(a<=t<=b for a,b in cov); dur=sum(b-a for a,b in cov)
    D=[d for d in r['damage'] if d[1]==g and not d[5]]
    ss=sorted(d[0] for d in D if d[2]==445579); rts=sorted({round(d[0],1) for d in D if d[2]==446005})
    C=[(c[0],c[4],c[3]) for c in r['casts'] if c[1]==g and c[2]=='cast']
    cl=Co.defaultdict(set)
    for d in D:
        if d[2]==845: cl[d[0]].add(d[3])
    cc={}
    for t,n,_ in C:
        if n=='Cleave': cc[t]=len(set().union(*[v for u,v in cl.items() if abs(u-t)<.15] or [set()]))
    gains=[t for t,w,st in A if w in('applybuff','applybuffstack')]; uses=[t for t,w,st in A if w in('removebuff','removebuffstack')]
    ref=[t for t,w,st in A if w=='refreshbuff']
    ssc=[t for t in ss if ins(t)]
    near=sum(any(-.02<=u-t<.12 for u in gains) for t in ssc)
    print(x,'span %.0f s'%dur,'strikes',len(ssc),'SD gains',len(gains),'uses',len(uses),'refresh',len(ref),'gain within .12 s of a strike',near,'exec casts in span',sum(n=='Execute' and ins(t) for t,n,_ in C))
    # interval of strikes between gains
    # after cleave: strike in .4-.7
    k=Co.defaultdict(lambda:[0,0,0])
    for t,n in cc.items():
        b='0' if n==0 else '1-2' if n<3 else '3-5' if n<6 else '6-9' if n<10 else '10+'
        i=sum(.4<=u-t<=.75 for u in ss); j=any(-.02<=u-t<.12 for u in ss)
        k[b][0]+=1;k[b][1]+=i>0;k[b][2]+=j
    print('  after Cleave [casts, strike .4-.75 s later, strike at once]',{a:tuple(v) for a,v in k.items()})
    h=Co.Counter()
    al=sorted((t,n) for t,n,_ in C if n in('Cleave','Execute','Overpower','Mortal Strike','Slam','Heroic Strike','Bladestorm','Colossus Smash','Rend'))
    for u in ss:
        i=bisect.bisect_left(al,(u-.3,''))-1
        # last ability at least .3 s earlier
        h[al[i][1] if i>=0 else None, round((u-al[i][0]),1) if u-al[i][0]<1.2 else 'late']+=1
    print('  last ability >=.3 s earlier:',h.most_common(14))
