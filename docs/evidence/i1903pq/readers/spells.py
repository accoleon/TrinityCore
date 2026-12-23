import json,pickle,collections as C,bisect,sys
E=json.load(open('eps2.json')); by=C.defaultdict(list)
for o in E:
    if o['cause'][0] in '4567': by[o['key']].append(o)
A=C.defaultdict(C.Counter); F=C.defaultdict(C.Counter); rows=[]
for k,os in by.items():
    P=pickle.load(open('pk/%s.pkl'%k,'rb')); m=P['mem']; ev=P['ev']
    D=C.defaultdict(list)
    for e in ev:
        if (e[2],e[3])==('damage','done'): D[e[4]['target_guid'][-4:]].append((e[0],m.get(e[1]),e[4]['spell'],e[4]['amount'],e[4]['kind']))
    for o in os:
        L=[x for x in D[o['cg']] if o['t0']-40<x[0]<=o['t0']]
        c=C.Counter(); f=None; fa=None
        for t,w,s,a,kd in L:
            if w==o['who']: c[s if s else 'white']+=a; f=f or (s,round(o['t0']-t,1))
            fa=fa or (w,s,round(o['t0']-t,1))
        tk=C.Counter()
        for t,w,s,a,kd in L:
            if w in('Blood','Brewmaster'): tk[s if s else 'white']+=a
        for s,a in c.items(): A[o['cause'][0]+' '+o['who']][s]+=a//1000
        F[o['cause'][:2]][fa and fa[:2]]+=1
        rows.append((o['cause'][:2],k,o['t0'],o['c'],o['who'],'first',fa,'who first',f,'who',c.most_common(4),'tank',tk.most_common(4)))
for k,c in sorted(A.items()): print(k,c.most_common(8))
print('first strike on it:'); 
for k,c in sorted(F.items()): print(k,c.most_common(9))
if len(sys.argv)>1:
    for r in sorted(rows,key=str): print(r)
