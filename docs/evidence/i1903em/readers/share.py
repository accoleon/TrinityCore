"""The share of the party's damage a focused Effigy takes (seconds with an order on it, a member near, every dealer alive), by the number of enemies hit in
that second; the damage a second by living dealers; and the tank's distance to the Effigy at its summon."""
import pickle,collections,bisect
from table import O,R,md,pc
rows=pickle.load(open('../scratch/rows.pkl','rb'))
S=collections.defaultdict(list);D=collections.defaultdict(list);d0=[];sp=collections.defaultdict(list)
tot={}
for d,o in O.items():
    for k,v in o['other'].items(): tot[(d,k)]=v
for r,seq in rows:
    v=tot.get((r['d'],r['k']),[]); T=[z[0] for z in v]
    q=[s[3] for s in seq[:3] if s[3] is not None]
    if q: d0.append(q[0])
    own=collections.Counter()
    for z in r['dm']: own[int((z[0]-r['ts'])//1000)]+=z[3]
    a=[i for i,s in enumerate(seq) if s[0]=='near, all alive, ordered']
    # over the whole ordered stretch: totals
    if len(a)>=3:
        lo=r['ts']+a[0]*1000; hi=r['ts']+(a[-1]+1)*1000; w=v[bisect.bisect_left(T,lo):bisect.bisect_left(T,hi)]
        oth=sum(z[4] for z in w); e=sum(own[i] for i in range(a[0],a[-1]+1)); n=len({(z[2],z[3]) for z in w})+1
        if e+oth: S['1-4' if n<5 else '5-9' if n<10 else '10+'].append(e/(e+oth)); D[seq[a[0]][4]].append(e/(len(a)))
for k,v in sorted(S.items()): print('enemies hit',k,'n',len(v),'Effigy share of party damage med',round(sorted(v)[len(v)//2],3),'p25',round(sorted(v)[len(v)//4],3),'p75',round(sorted(v)[3*len(v)//4],3))
for k,v in sorted(D.items()): print('living members',k,'damage/s on it while ordered, k',round(sorted(v)[len(v)//2]/1e3),len(v))
print('tank distance at the summon: n',len(d0),'med',md(d0),'p25',pc(d0,.25),'p75',pc(d0,.75),'p90',pc(d0,.9),'over 30 yd',sum(x>30 for x in d0),'over 9 yd',sum(x>9 for x in d0))
