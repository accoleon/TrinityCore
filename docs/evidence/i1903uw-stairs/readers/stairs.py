"""stairs.py GLOB: per key, the stairs fight (creatures first fought within the first cluster after Sentinel): begin, end, creatures; damage taken a member
from each spell; hits of the volley; deaths."""
import pickle,glob,sys,collections as C
for f in sorted(glob.glob(sys.argv[1])):
    d=pickle.load(open(f,'rb')); cr=[x for x in d['cr'].values() if x['entry'] in (245143,245139,245146,245148,245189,245190,245217) or 'Warbringer' in (x['name'] or '') or 'Totemcaller' in (x['name'] or '') or 'Mystic' in (x['name'] or '') or 'Beasttamer' in (x['name'] or '') or 'Saberfang' in (x['name'] or '')]
    wb=sorted([x for x in cr if x['entry']==245146],key=lambda x:x['first'])
    if not wb: print(d['name'],'no warbringer'); continue
    t0=min(x['first'] for x in cr); 
    # stairs: up to a gap of all fights
    ends=0; grp=[]
    for x in sorted(cr,key=lambda x:x['first']):
        if grp and x['first']>max(y['last'] for y in grp)+2: break
        if grp and x['first']>t0+45: break
        grp.append(x)
    e=max(y['last'] for y in grp)
    tk=C.defaultdict(lambda:[0,0,0])
    for r in d['taken']:
        if t0-1<=r[0]<=e+1:
            v=tk[(r[3],str(r[2])[:22])]; v[0]+=1; v[1]+=r[4]; v[2]+=r[5]
    print(f"{d['name']} L{d['level']} a{d['a']:.0f} pull +{t0-d['a']:.0f} dur {e-t0:.0f} s: "+', '.join(f"{n}x{c}" for n,c in C.Counter(x['name'] for x in grp).items())+f" | WB join {[round(x['first']-t0) for x in wb if x['first']<=e]} die {[round((x['dead'] or 0)-t0) for x in wb if x['first']<=e]} | deaths {[(round(q[0]-t0),q[1]) for q in d['deaths'] if q[0]<=e+30]}")
    print('    ',' '.join(f"{k[1]}:{v[0]}x {(v[1]+v[2])/1e6:.1f}M" for k,v in sorted(tk.items(),key=lambda x:-x[1][1]-x[1][2])[:9]))
