"""Frantic Frenzy bleed: first strike, last strike and last tick on each creature that lived, every cast of a recording. Medians."""
import pickle,collections as C,statistics as st
def rep(lab,D):
    D=sorted(D); by=C.defaultdict(list)
    for t,tg,tk,a in D: by[tg].append((t,tk,a))
    r=[]
    for tg,v in by.items():
        g=[];
        for x in v:
            if g and x[0]-g[-1][0]>3: r.append(g); g=[]
            g.append(x)
        r.append(g)
    out=[]
    for g in r:
        s=[x[0] for x in g if not x[1]]; k=[x[0] for x in g if x[1]]
        if len(s)==5 and len(k)>=4 and k[-1]-s[-1]>4: out.append((s[-1]-s[0],k[0]-s[0],k[-1]-s[-1],len(k),st.median([b-a for a,b in zip(k,k[1:])] ) if len(k)>1 else 0))
    if out: print(lab,'windows',len(out),'strikes span %.2f first tick after first strike %.2f last tick after last strike %.2f (q %.2f-%.2f) ticks %.1f spacing %.2f'%(*(st.median(o[i] for o in out) for i in range(3)),*st.quantiles([o[2] for o in out],n=10)[::8],st.mean(o[3] for o in out),st.median(o[4] for o in out)))
R=pickle.load(open('refa.pkl','rb'))['26582959']
D=[(d[0],d[3],d[5],d[4]) for d in R['damage'] if d[1]==2 and d[2]==1244079]
rep('ref all',D); rep('ref first stand',[d for d in D if d[0]<60])
for k in pickle.load(open('our3.pkl','rb')).values():
    g=[g for g,s in k['members'].items() if s=='Feral'][0]
    rep(k['name'],[(r[0],r[5]['target_guid'],r[5]['kind']=='periodic',r[5]['amount']) for r in k['rows'] if r[1]==g and r[2]=='damage.done' and r[5]['spell']==1244079])
