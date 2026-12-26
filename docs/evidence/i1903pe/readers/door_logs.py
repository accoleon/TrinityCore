#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Nalorakk's fight in the stored logs: every member's distance from the tank as it begins, who dies in it and acts again, with what brought it back,
and every step of a member over 40 yd within 2 s."""
import sys, importlib.machinery, importlib.util, os, glob, math
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
W=m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')
for ref in sorted(os.path.basename(p)[:-5] for p in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json')):
    try: r=m.mpc.resolve_ref(ref,W); P=r.players(); act,ab=r.master()
    except BaseException: continue
    ev=lambda d: r.events(d,'Friendlies',extra_ok=True,check=False); F=r.fs
    boss={i for i,x in act.items() if x.get('name')=='Nalorakk'}
    dd=sorted(F(e['timestamp']) for e in ev('DamageDone') if e.get('targetID') in boss)
    if not dd: print(ref,'no Nalorakk'); continue
    a,b=dd[0],dd[-1]
    pos={p:[] for p in P}
    for d,who in (('Casts','sourceID'),('DamageTaken','targetID'),('Healing','targetID'),('DamageDone','sourceID')):
        for e in ev(d):
            q=e.get(who)
            if q in pos and e.get('x') is not None and a-20<=F(e['timestamp'])<=b+2 and (e.get('resourceActor',1)==(1 if who=='sourceID' else 2)): pos[q].append((F(e['timestamp']),e['x']/100,e['y']/100))
    tank=next((p for p in P if P[p]['role']=='tank' or P[p]['spec'] in ('Guardian','Brewmaster','Blood','Vengeance') or (P[p]['cls'],P[p]['spec']) in (('Paladin','Protection'),('Warrior','Protection'))),None)
    near=lambda q,t: min((x for x in pos[q]),key=lambda x:abs(x[0]-t),default=None)
    T=near(tank,a+3); out=[]
    for p in P:
        pos[p].sort(); x=near(p,a+3)
        if T and x: out.append((P[p]['spec'],round(math.dist(x[1:],T[1:]))))
    dead=[(F(e['timestamp']),e['targetID']) for e in ev('Deaths') if e.get('targetID') in P and a-60<=F(e['timestamp'])<=b]
    back=[]
    for t,p in dead:
        n=[F(e['timestamp']) for e in ev('Casts') if e.get('sourceID')==p and t+1<F(e['timestamp'])<=b]
        res=[ab.get(e['abilityGameID']) for e in ev('Casts') if e.get('targetID')==p and t<F(e['timestamp'])<=(n[0] if n else b) and any(k in str(ab.get(e['abilityGameID'])) for k in ('Rebirth','Raise Ally','Intercession','Soulstone','Convoke','Ankh','Reincarnation'))]
        back.append((P[p]['spec'],round(t-a),'acts again '+str(round(n[0]-a)) if n else 'stays dead',res))
    jumps=[(P[p]['spec'],round(v[0]-a),round(math.dist(u[1:],v[1:]))) for p in P for u,v in zip(pos[p],pos[p][1:]) if v[0]-u[0]<2 and math.dist(u[1:],v[1:])>40]
    print(ref,f'fight {b-a:.0f} s','distance to the tank at the start',out,'deaths',back,'jumps',jumps[:6])
