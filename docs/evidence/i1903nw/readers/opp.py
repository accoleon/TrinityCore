import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
s='Warrior-Arms'
g=C.defaultdict(list);lag=[]
for r,X in D['ref'].items():
    if s not in X: continue
    p=X[s]; n=0; st=[]
    for x in sorted((x for x in p['a'] if x[2]==456120),key=lambda x:x[0]):
        n={'applybuff':1,'applybuffstack':x[3],'removebuffstack':x[3],'removebuff':0}.get(x[1],n); st.append((x[0],n))
    ts0=[x[0] for x in st]
    cs=[t for t,x in p['c'] if x==7384]; cst=sorted(t for t,x in p['c'] if x==167105); av=spans(p['a'],{107574},1)
    w=[x for x in p['d'] if x[1] in(315961,7384) and x[5] not in BOSS]; ts=[x[0] for x in w]
    for t in cs:
        i=bisect.bisect_right(ts0,t-.003)-1; k=st[i][1] if i>=0 else 0
        if any(0<=t-c<11 for c in cst) or any(a<=t<=b for a,b in av): continue
        i=bisect.bisect_left(ts,t-.05);j=bisect.bisect_right(ts,t+.8)
        dn=[x for x in w[i:j] if x[1]==315961]
        B=C.defaultdict(set)
        for x in dn:B[x[0]].add(x[4])
        if dn: lag.append(dn[0][0]-t)
        n=len({x[4] for x in dn}); 
        for x in w[i:j]:
            if x[6]: continue
            if x[1]==315961 and n<=5: g[('dread',k,x[3])].append(x[2]); 
            if x[1]==7384: g[('op',k,x[3])].append(x[2])
for q in('op','dread'):
    for k in(0,1,2,3):
        a,b=g.get((q,k,False),[]),g.get((q,k,True),[])
        if a and b: print(q,'stacks',k,len(a),len(b),'non %.0f crit %.0f ratio %.2f  vs0 non %.2f crit %.2f'%(S.median(a),S.median(b),S.median(b)/S.median(a),S.median(a)/S.median(g[(q,0,False)]),S.median(b)/S.median(g[(q,0,True)])))
print('lag',S.median(lag),sorted(lag)[len(lag)//10],sorted(lag)[9*len(lag)//10])
# ours
g=C.defaultdict(list);lag=[]
for X in D['ours'].values():
    p=X[s]; w=[x for x in p['d'] if x[1] in(315961,7384)]
    ts=[x[0] for x in w]
    op=[x for x in w if x[1]==7384]
    for x in op:
        i=bisect.bisect_left(ts,x[0]);d=[y for y in w[i:i+40] if y[1]==315961 and y[0]-x[0]<.8]
        if d: lag.append(d[0][0]-x[0])
print('ours lag',S.median(lag))
