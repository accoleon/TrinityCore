import pickle,collections,statistics as st
X=pickle.load(open('norm.pkl','rb'))
from plan import role
from q1 import fold
from q1b import gains
from norm import bell,SP
R=collections.defaultdict(list)
for q in X:
    B=bell(q); F=fold(q); g=sorted((t,m if q['src']=='log' else role(m)) for t,m,_ in gains(q))
    cures=[(d[0],d[3],'P' if d[2]==383015 else 'C' if d[2]==4987 else 'B' if d[2]==6940 else 'S') for d in q['D']]
    if q['src']!='log': cures+=[(c['e'],c['m'],'P') for c in F if c['why']=='dispel' and not c['disp']]
    else: cures+=[(c['e'],c['m'],'S') for c in F if c['why']=='removedebuff' and not c['disp'] and c['e']-c['st'][-1][0]<11.9]
    for i,b in enumerate(B):
        a=B[i-1] if i else 0
        G=[x for x in g if a<x[0]<=b]
        if not G or any(a<t<b+1 for t,m in q['death'] ): continue
        big=len(G)>=9; pct=any(a<c[0]<=b and c[2]=='P' for c in cures)
        T=[e for e in q['taken'] if e['s']==SP and a<e['t']<=b+4]
        f=lambda e:(e['dmg']+e['ab']+e['over'])/q['mx'][e['m']]*100
        four=[x for x in G if x[1]!='Blood']
        cu=[c for c in cures if a<c[0]<=b+2]
        rem=[]
        for c in cu:
            fr=next((k for k in F if k['m']==c[1] and abs(k['e']-c[0])<.3),None)
            if fr: rem.append((c[2],sum(1 for x in G if x[1]==c[1] and fr['s']-.1<=x[0]<=fr['e']+.05),c[1]))
        R[q['src'],'big' if big else 'small','totem' if pct else 'none'].append(dict(g=len(G),tank=len(G)-len(four),who=len({x[1] for x in four}),d4=sum(f(e) for e in T if e['m']!='Blood'),dT=sum(f(e) for e in T if e['m']=='Blood'),nc=collections.Counter(c[0] for c in rem),sr=collections.defaultdict(list,{k:[x[1] for x in rem if x[0]==k and x[2]!='Blood'] for k in 'PCSB'}),first=min(x[0] for x in G),last=max(x[0] for x in G),b=b,sp=[e for e in T],
          bys=collections.Counter(x[1] for x in G)))
for k,v in sorted(R.items()):
    m=lambda f:round(st.mean(f(x) for x in v),1)
    allr=lambda c:[s for x in v for s in x['sr'][c]]
    print(k,'n',len(v),'stacks',m(lambda x:x['g']),'tank',m(lambda x:x['tank']),'non-tank bearers',m(lambda x:x['who']),'four % mean',m(lambda x:x['d4']),'med',round(st.median(x['d4'] for x in v)),'tank %',m(lambda x:x['dT']),'cures/volley',{c:m(lambda x:x['nc'][c]) for c in'PCSB'},'stacks per cure of the four',{c:round(st.mean(allr(c)),2) for c in 'PCSB' if allr(c)},'span %.1f'%m(lambda x:x['last']-x['first']),'last->bellow',m(lambda x:x['b']-x['last']),'by',{r:round(sum(x['bys'][r] for x in v)/len(v),1) for r in('Holy','Elem','Arms','Subt','Blood')})
pickle.dump({k:v for k,v in R.items()},open('vol.pkl','wb'))
