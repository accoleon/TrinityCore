"""logway.py LOG.pkl BOSSNPC [T0 T1]: packway for a stored log: each creature's yards to the tank and to the boss, casts begun/done by the creatures, interrupts, grips and stuns by members."""
import pickle,sys,math,bisect,collections as C
d=pickle.load(open(sys.argv[1],'rb')); E=int(sys.argv[2]); T0,T1=(float(x) for x in (sys.argv[3:5] or (-6,16))); T=d['T']; act=d['act']; pl=d['pl']; ab=d['ab']
bid=[k for k,v in act.items() if v.get('gameID')==E]; b0=min(e['timestamp'] for e in T['DamageDone','Friendlies'] if e.get('targetID') in bid)
P=C.defaultdict(list); K=C.defaultdict(list)
for (w,s),ev in T.items():
    for e in ev:
        t=(e['timestamp']-b0)/1000
        if not T0-3<=t<=T1+3: continue
        if 'x' in e and not e.get('fake'):
            a=e.get('resourceActor'); u=e.get('sourceID') if a==1 else e.get('targetID'); i=(e.get('sourceInstance') if a==1 else e.get('targetInstance')) or 0
            P[u,i].append((t,e['y']/100,-e['x']/100))
        if (w,s)==('Casts','Enemies'): K[int(t//1)].append(f"{act.get(e['sourceID'],{}).get('gameID',0)%1000}{'>' if e['type']=='begincast' else '!'}{e['abilityGameID']}")
        if (w,s)==('Casts','Friendlies') and e['type']=='cast' and e['sourceID'] in pl and not e.get('fake') and any(q in str(ab.get(e['abilityGameID'])) for q in('Grip','Kick','Shear','Freeze','Pummel','Rebuke','Grasp','Asphyx','Storm Bolt','Capacitor','Shockwave','Hammer of Justice','Blood Boil','Limb','Gorefiend','Thunderstorm','Shield')): K[int(t//1)].append(f"{pl[e['sourceID']]['spec'].split('-')[1][:4]}:{ab.get(e['abilityGameID'])}")
for v in P.values(): v.sort()
def at(v,t):
    p=min(v,key=lambda q:abs(q[0]-t)); return p[1:] if abs(p[0]-t)<1.5 else None
tank=next(k for k,v in pl.items() if v['spec'].split('-')[1] in('Blood','Guardian','Protection','Brewmaster','Vengeance'))
for s in range(int(T0),int(T1)+1):
    p=at(P[tank,0],s); bo=next((at(v,s) for (u,i),v in P.items() if u in bid and at(v,s)),None)
    if not p: continue
    o=[]
    for (u,i),v in sorted(P.items()):
        n=act.get(u,{}).get('gameID',0) if u not in pl else 0
        if u in pl or u in bid or act.get(u,{}).get('type') in('Pet',None) : continue
        q=at(v,s)
        if q: o.append(f"{n%1000}:{math.dist(p,q):.0f}/{round(math.dist(bo,q)) if bo else '-'}")
    print(f'{s:+d} tank {p[0]:.0f},{p[1]:.0f} boss {round(math.dist(p,bo)) if bo else "-"} |',' '.join(o)[:200],'|',' '.join(K[s])[:260])
