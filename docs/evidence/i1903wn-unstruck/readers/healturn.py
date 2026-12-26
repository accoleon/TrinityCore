"""healturn.py FILE.sqlite...: creatures of the first two gathers that swing at the tank before the tank has damaged them: after an effective heal on the tank by the healer, at whom the creature's next swing goes, both
sides; and the healer's heal casts a second in those seconds beside the rest of the gather."""
from contact import *
def row(n,L):
    a=C.Counter();cs=[0,0.];ce=[0,0.];ex=[]
    for K in L:
        hi=end2(K);F,A=first(K);tk=tankof(K);he=next(g for g in K['members'] if K['members'][g][2]=='healer');H=[h for h in heals(K) if h[2]==tk and h[3]>0]
        sw=C.defaultdict(list)
        for x in K['taken']:
            if x[4]==0 and x[3] and 0<=x[0]<=hi: sw[x[2]].append((x[0],x[1]))
        iv=[]
        for u,v in sw.items():
            v.sort();f=F.get(u,9e9)
            if v[0][1]!=tk or v[0][0]>=f: continue
            iv.append((v[0][0],min(f,v[0][0]+10)))
            h=next((h for h in H if v[0][0]-1.0<=h[0]<f),None)
            nx=next((w for w in v if h and w[0]>max(h[0]+.15,v[0][0]) and w[0]<=f+.3 and w[0]<h[0]+4),None)
            dm=any(g!=tk and t<(nx[0] if nx else 0) for g,(t,sp) in A.get(u,{}).items())
            if h: a['healed']+=1
            if nx: a['next at '+K['members'][nx[1]][2]+(' (a member had damaged it)' if dm else '')]+=1;ex.append(round(nx[0]-h[0],1))
        cast=[t for t,g,s in ((x[0],x[1],x[2]) for x in (K.get('casts') or [])) if g==he] or [t for t,g,f_,ty,d in K['ev'] if g==he and f_=='rotation' and ty=='cast_verified'] if 'ev' in K else [x[0] for x in K['casts'] if x[1]==he]
        m=[any(p<=s/4<=q_ for p,q_ in iv) for s in range(int(hi*4))]
        for s,z in enumerate(m):
            k=sum(s/4<=t<s/4+.25 for t in cast);w=cs if z else ce;w[0]+=k;w[1]+=.25
    print(n,dict(a),'healer casts a second then',round(cs[0]/max(cs[1],1),2),'else',round(ce[0]/max(ce[1],1),2))
L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
row('logs',L)
for f in sys.argv[1:]: row(pathlib.Path(f).stem,[K for K in keys(f) if not(pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv')])
