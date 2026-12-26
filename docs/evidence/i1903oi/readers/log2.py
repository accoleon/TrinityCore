import pickle,sys,math,bisect,collections as C
D=pickle.load(open(f'log-{sys.argv[1]}.pkl','rb')); pl=D['pl']; A,B=float(sys.argv[2]),float(sys.argv[3])
P=C.defaultdict(list)
for t,typ,who,ty,s,tg,n,q,x,y,ra,a,ti,si in D['ev']:
    if x is not None and a in pl: P[a].append((t,x/100,y/100,typ))
def pos(g,t):
    v=P[g]; i=bisect.bisect([z[0] for z in v],t)
    if i==0 or i==len(v): return None
    a,b=v[i-1],v[i]; f=(t-a[0])/max(.001,b[0]-a[0]); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]),min(t-a[0],b[0]-t)
tank=next(g for g,p in pl.items() if 'Brew' in p['spec'])
print('events with place by member',{pl[g]['spec']:(len([1 for z in v if A<=z[0]<B])) for g,v in P.items()})
for g in pl:
    print('\n##',pl[g]['spec']); last=None; ls=None
    for z in P[g]:
        if A<=z[0]<B and (ls is None or z[0]-ls>=0.7):
            p=pos(tank,z[0]); v=math.dist(last[1:3],z[1:3])/(z[0]-last[0]) if last else 0
            print(f'{z[0]:.1f}({z[1]:.0f},{z[2]:.0f}){z[3][:6]} d{math.dist(p[:2],z[1:3]) if p else -1:.0f} v{v:.1f}',end=' | '); last=z; ls=z[0]
print('\n\nCASTS+BUFFS of dealers')
for g in pl:
    if g==tank: continue
    print('\n##',pl[g]['spec']);seen=set()
    for t,typ,who,ty,s,tg,n,q,x,y,ra,a,ti,si in D['ev']:
        if A-10<=t<B and s==g and typ=='Casts' and ty in('cast',): print(f'{t:.1f} {n}',end='; ')
    print('\n  buffs:',end='')
    for t,typ,who,ty,s,tg,n,q,x,y,ra,a,ti,si in D['ev']:
        if A-10<=t<B and tg==g and typ=='Buffs' and ty in('applybuff','removebuff') : print(f'{t:.1f}{"+" if ty=="applybuff" else "-"}{n}',end='; ')
