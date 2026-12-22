"""cdcount.py: casts of the same spells (60 s cooldown and longer in a bot party's rows) begun outside bosses, by creatures alive (0 | 1-2 | 3-4 | 5-7 | 8+): the reference beside run 7,
by member and, for the bot parties, the spells most often begun with one or two alive"""
import collections as C, budget as B, sys
R=B.ref(); PS=B.load(); print('reference cast row',R0:=B.pickle.load(open(B.W+'/pk/ref.pkl','rb'))['casts'][0]); R0=B.pickle.load(open(B.W+'/pk/ref.pkl','rb'))
cd={}
for P in PS:
    for t,m,sp,c in P['f']['casts']:
        if c>=60000: cd[m,sp]=c
bn=lambda a:0 if a==0 else 1 if a<3 else 2 if a<5 else 3 if a<8 else 4
o=C.defaultdict(C.Counter); s=C.defaultdict(C.Counter); bs=set(range(507-(507-270),507))|set(range(919,1143))
for r in R0['casts']:
    t,m,sp=r[:3]
    if (m,sp) in cd and 0<=t<R['n'] and int(t) not in bs: k=bn(R['al'][int(t)]); o[m][k]+=1; s[m,sp][k]+=1
tot=C.Counter()
for v in o.values(): tot.update(v)
print('reference',{m:[v[k] for k in range(5)] for m,v in o.items()},'all',[tot[k] for k in range(5)])
fight=C.Counter(bn(R['al'][x]) for x in range(R['n']) if x not in bs); print('reference seconds by creatures alive',[fight[k] for k in range(5)])
for lv in(20,24):
    G=[P for P in PS if P['lv']==lv]; T=C.Counter(); q=C.defaultdict(C.Counter); sec=C.Counter()
    for P in G:
        b=set(B.rng(P,3))|set(B.rng(P,7))
        sec.update(bn(P['al'][x]) for x in range(P['n']) if x not in b)
        for t,m,sp,c in P['f']['casts']:
            if c>=60000 and 0<=t<P['n'] and int(t) not in b: k=bn(P['al'][int(t)]); T[k]+=1; q[m,sp][k]+=1
    print(f'+{lv}: {len(G)} parties, all',[T[k] for k in range(5)],'seconds',[sec[k] for k in range(5)])
    for (m,sp),v in sorted(q.items(),key=lambda x:-x[1][1])[:16]: print('  ',m,sp,f'cd {cd[m,sp]//1000} s',[v[k] for k in range(5)],'reference',[s[m,sp][k] for k in range(5)])
