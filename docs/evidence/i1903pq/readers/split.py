import json,pickle,collections as C
E=json.load(open('eps2.json')); P={}
S=C.defaultdict(lambda:[0,0,0.]);
for k in {o['key'] for o in E}:
    p=pickle.load(open('pk/%s.pkl'%k,'rb')); P[k]=[(e[0],e[4]['result']) for e in p['ev'] if (e[2],e[3])==('passage','result') and e[4].get('means')=='conceal'], any((e[2],e[3])==('passage','uncover') for e in p['ev'])
print(P)
for o in E:
    if o['cause'][0] not in '4567': continue
    c=any(-1<=o['t0']-t<=25 for t,_ in P[o['key']][0])
    s=S[o['cause'][:2],c]; s[0]+=1; s[1]+=o['t1']-o['t0']+2; s[2]+=o['dmg']
for k,v in sorted(S.items()): print(k,v[0],round(v[1]/24,2),round(v[2]/24,2))
for c in(True,False): print(c,round(sum(v[1] for k,v in S.items() if k[1]==c)/24,1))
print('by set: causes 4-7, after a conceal passage / else, s a key')
for s,n in(('mj',8),('nb',8),('no',8)):
    a=[o for o in E if o['key'].startswith(s) and o['cause'][0] in '4567']; w=[o for o in a if any(-1<=o['t0']-t<=25 for t,_ in P[o['key']][0])]
    np=sum(1 for k in P if k.startswith(s) and P[k][0])
    f=lambda x:round(sum(o['t1']-o['t0']+2 for o in x),1)
    print(s,'passages',np,'after',f(w),'per passage',f(w)/max(np,1),'other per key',(f(a)-f(w))/n, C.Counter(o['cause'][:2] for o in a if o not in w))
    late=[o for o in a if o not in w]
    print('   other by second since the party first struck that creature', C.Counter(min(9,int(max(o['first'].values(),default=-1))) for o in late))
