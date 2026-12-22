"""stacks.py REFA.pkl (../i1903gs/ref_all.py): own buffs whose stacks run out one by one: a removebuffstack that comes a fixed time after an applying event.
adds = applybuff and applybuffstack, plus a refreshbuff alone (at the stack limit)"""
import sys,pickle,collections as Co
R=pickle.load(open(sys.argv[1],'rb')); T=Co.defaultdict(lambda:[0,Co.Counter(),0]); N={}
for x,r in R.items():
    N.update(r['names'])
    for g,i in r['players'].items():
        sp=i['spec'].split('-')[1]
        if sp not in('Arms','Outlaw'): continue
        E=Co.defaultdict(list)
        for t,ty,w,s,src,tg,st in r['auras']:
            if tg==g and src==g and ty=='Buffs': E[s].append((t,w))
        for s,v in E.items():
            v.sort(); ad=[t for t,w in v if w!='removebuffstack' and w!='removebuff']
            for t,w in v:
                if w!='removebuffstack': continue
                T[sp,s][0]+=1
                for D in {round(t-a,1) for a in ad if 1<t-a<61}: T[sp,s][1][D]+=1
for (sp,s),(n,c,_) in sorted(T.items(),key=lambda k:-k[1][0]):
    if n<15: continue
    c2=Co.Counter()
    for D,k in c.items(): c2[round(D)]=max(c2[round(D)],k+c.get(round(D+.1,1),0))
    D,k=c2.most_common(1)[0]
    print('%-7s %8d %-28s %4d single stacks lost, best fixed age %3d s: %.2f'%(sp,s,N.get(s),n,D,k/n))
