# no list of spells: for each enemy ability that lands on a member, which of ITS OWN party's casts come in the 6 s after far more often than otherwise. All five own logs.
import pickle,bisect,collections as C
E='/home/accoleon/wowmidnight-runtime/evidence/'
K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}
r=refs[23320902]; u=next(v for v in r['U'].values() if v.get('hit')); print('hit row',u['hit'][0])
H=C.defaultdict(lambda:C.defaultdict(list)); nm={}
for run,k in K.items():
    r=refs[run]; nm.update(r['ab']); nm.update(k['ab'])
    for v in r['U'].values():
        for h in v.get('hit') or []:
            H[(v['name'],h[4])][run].append(h[0])
out=[]
for ab,by in H.items():
    n=sum(map(len,by.values()))
    if ab[1] in(0,1) or n<5: continue
    a=C.Counter(); base=C.Counter(); who=C.defaultdict(set); T=0; TT=0
    for run,k in K.items():
        ts=sorted(by.get(run,[])); w=[]
        for t in ts:
            if not w or t>w[-1][1]: w.append([t,t+6])
        if not w: continue
        st=[x[0] for x in w]; T+=6*len(w); end=max(c[0] for c in k['casts']); TT+=end
        for c in k['casts']:
            if c[3]!='cast' or c[2]==1 or c[1] not in k['pl']: continue
            i=bisect.bisect(st,c[0])-1; name=k['ab'].get(c[2],c[2])
            base[name]+=1
            if i>=0 and c[0]<=w[i][1]: a[name]+=1; who[name].add(k['pl'][c[1]][0].split('-')[0])
    if T<12: continue
    top=sorted(((a[s]/max(.5,base[s]*T/TT),a[s],base[s],s) for s in a if a[s]>=3 and base[s]<=60),reverse=True)[:9]
    out.append((n,ab,T,[f"{s}({'/'.join(sorted(who[s]))}) {x} of {b}, {l:.1f}x" for l,x,b,s in top if l>=1.8]))
for n,ab,T,t in sorted(out,key=lambda x:-x[0])[:34]:
    if t: print(f"\n{ab[0]}: {nm.get(ab[1],ab[1])} {ab[1]} hits {n}:",'; '.join(t))
