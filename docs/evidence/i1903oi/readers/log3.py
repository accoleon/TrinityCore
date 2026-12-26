# logged first gathers: yards of each member to its tank (T: the tank's yards along the first 60 s from its place at 12 s), every 3 s
import pickle,sys,math,bisect,collections as C
for r in sys.argv[1:]:
    D=pickle.load(open(f'log-{r}.pkl','rb')); pl=D['pl']; P=C.defaultdict(list)
    for e in D['ev']:
        if e[8] is not None and e[11] in pl: P[e[11]].append((e[0],e[8]/100,e[9]/100))
    def pos(g,t):
        v=P[g]; i=bisect.bisect([z[0] for z in v],t)
        if i==0 or i==len(v) or v[i][0]-v[i-1][0]>6: return None
        a,b=v[i-1],v[i]; f=(t-a[0])/max(.001,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
    tank=next(g for g,p in pl.items() if any(k in p['spec'] for k in('Brewm','Blood','Vengeance','Guardian','Protection')))
    print('log',r); T=range(12,57,3); print('  s'.ljust(24),*[f'{t:4d}' for t in T])
    for g,p in pl.items():
        o=[]
        for t in T:
            a,b=pos(g,t),pos(tank,t)
            if g==tank: c=pos(tank,t+3); o.append(f'{math.dist(b,c)/3:.0f}' if b and c else '-')
            else: o.append(f'{math.dist(a,b):.0f}' if a and b else '-')
        print('  '+(p['spec']+(' yd/s' if g==tank else '')).ljust(22),*[f'{x:>4s}' for x in o])
