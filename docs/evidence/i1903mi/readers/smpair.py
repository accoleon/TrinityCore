import json,glob,collections as C,statistics as st
A={}
for fn in sorted(glob.glob('sm-*.json')):
    d=json.load(open(fn)); T=C.defaultdict(list);H=[]
    for j in d['ev']:
        k=(j['targetID'],j.get('targetInstance'));u=j.get('unmitigatedAmount');b=set(j.get('buffs','').split('.'))
        if u: (T[k].append((j['timestamp'],u,b)) if j.get('tick') else H.append((j['timestamp'],k,u,b)))
    v=[]
    for t,k,u,b in H:
        n=[x for x in T[k] if t<x[0]<t+2300]
        if n and u<2*n[0][1] and not ({'102558','204066','50334','213708'}&(b|n[0][2])): v.append(n[0][1]/u)
    print(fn,d['spec'],len(v),'%.3f'%st.median(v) if v else '-',{x[0] for x in d['tal']}&{117181,117183,117193,117179} , 'talents',len(d['tal']))
