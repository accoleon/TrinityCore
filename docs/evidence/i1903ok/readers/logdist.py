# logged: yards of each creature to the tank by second (its place in the last 3 s), and the tank's place; the first strike on each creature
import pickle,sys,math,bisect
D=pickle.load(open(f'log-{sys.argv[1]}.pkl','rb')); pl=D['pl']; A,B=map(int,sys.argv[2:4])
tank=next(g for g,p in pl.items() if any(k in p['spec'] for k in('Brewm','Blood','Vengeance','Guardian','Protection')))
P={}; F={}
for e in D['ev']:
    if e[8] is not None and e[11] is not None:
        k=e[11] if e[11] in pl else (e[11],e[12] if e[11]==e[5] else e[13]); P.setdefault(k,[]).append((e[0],e[8]/100,e[9]/100))
    if e[1]=='DamageDone' and e[2]=='Friendlies' and e[5] not in pl: F.setdefault((e[5],e[12]),(e[0],e[6],pl.get(D['ow'].get(e[4],e[4]),{}).get('spec')))
for v in P.values(): v.sort()
def at(k,t,w=3):
    v=[p for p in P[k] if p[0]<=t and t-p[0]<=w]; 
    if v: return v[-1][1:]
    v=[p for p in P[k] if t<p[0]<t+1]; return v[0][1:] if v else None
print('first strikes',sorted((round(f[0],1),k[0],k[1],f[1],f[2]) for k,f in F.items() if f[0]<50))
for t in range(A,B,2):
    T=at(tank,t,5); o=sorted(round(math.dist(at(k,t),T)) for k in P if isinstance(k,tuple) and at(k,t))
    print(t,'tank',[round(x) for x in T],'near',sum(x<=8 for x in o),'known',len(o),o)
