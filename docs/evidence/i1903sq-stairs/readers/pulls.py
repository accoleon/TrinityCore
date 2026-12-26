"""pulls.py PKL...: the stretch as pulls (creatures whose lives overlap), each creature's first contact, death and life, the party's damage a second."""
import pickle,sys,collections as C
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); a=d['a']
    cr=[x for x in d['cr'].values() if x['entry'] and (x['dead'] or sum(x['dmg'].values())>1e6 or x['maxhp'] and x['maxhp']>3e6) ]
    cr=[x for x in cr if not x['name'].endswith('Totem')]
    cr.sort(key=lambda x:x['first'])
    P=[]
    for x in cr:
        e=x['dead'] or x['last']; x['end']=e
        if P and x['first']<=P[-1][1]+1: P[-1][1]=max(P[-1][1],e); P[-1][2].append(x)
        else: P.append([x['first'],e,[x]])
    print(f"== {d['name']} +{d['level']} {'/'.join(d.get('group') or [])} Sentinel ends {a:.0f}, Nanea ends {d['b']:.0f}, stretch {d['b']-a:.0f} s; deaths {[(round(q[0]-a),q[1],q[2]) for q in d['deaths']][:8]}")
    pe=a
    for s,e,xs in P:
        g=C.OrderedDict()
        dm=sum(v for t,m,_,_,v,_,_ in d['done'] if s<=t<=e)
        hp=sum((x['maxhp'] or 0) for x in xs)
        print(f"  +{s-a:5.1f}..{e-a:5.1f} fight {e-s:5.1f} s (walk before {s-pe:.1f}) party {dm/(e-s)/1e6:.2f} M/s, health {hp/1e6:.0f} M"); pe=e
        for x in xs: print(f"       {x['name'][:22]:22s} hp {(x['maxhp'] or 0)/1e6:5.1f} +{x['first']-s:5.1f} dies +{x['end']-s:5.1f}{'' if x['dead'] else ' (not dead '+str(x.get('by'))+')'} life {x['end']-x['first']:5.1f}  at {x['pos'] and tuple(round(q) for q in x['pos'])}")
