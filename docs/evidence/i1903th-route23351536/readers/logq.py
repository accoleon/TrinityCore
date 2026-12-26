import pickle,sys,collections
o=pickle.load(open(f'log{sys.argv[1]}.pkl','rb'))
P={g:s[1].split('-')[-1][:5] if isinstance(s[1],str) else str(s[1]) for g,s in o['players'].items()}
L={}
for t,s,k,a,am,hp,mx,x,y in o['hit']:
    if k[0] in P: continue
    d=L.setdefault(k,dict(f=t,by=P.get(s,'?'),l=t,dmg=0,pts=[],x=None))
    d['l']=t;d['dmg']+=am;d['pts'].append((t,am,s))
    if x and d['x'] is None:d['x']=(x/100,y/100)
for k,d in sorted(L.items(),key=lambda z:z[1]['f']):
    print(f"{d['f']:6.1f}-{d['l']:6.1f} {d['l']-d['f']:5.0f}s {o['actors'].get(k[0],('?',0))[0][:22]:22} {k[1]:3} by {d['by']} {d['dmg']/1e6:6.1f}M")
