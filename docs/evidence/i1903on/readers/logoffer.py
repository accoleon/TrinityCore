#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""The +20 logs before The Hoardmonger: members over N yards from the tank while a creature of a fight lives, by stretch. logoffer.py"""
import sys, importlib.machinery, importlib.util, math
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml')
for ref in ('22537757','23320902','23351536','24460440','24953478','27648502','27677950'):
    r=m.mpc.resolve_ref(ref,m.mpc.WclCache(m.mpc.runtime_root()/'cache'/'warcraftlogs')); P=r.players(); act,ab=r.master(); pos=r.positions(); d,taken,side=m.places.log_side(m.mpc,dun,r)
    B=m.places.place_bounds(dun.places,side,{p['boss'] for p in dun.places if p.get('boss')},log=ref); end=next((a for n,a,b in B if n=='The Hoardmonger'),300)
    T=next(i for i,p in P.items() if p['role']=='tank')
    def at(i,t):
        s=pos.get(i) or pos.get(str(i)) or pos.get(f'{i}.0'); x=m.mpc.near_sample(s,t,3) if s else None; return x and (x[1],x[2])
    print('==',ref,'boss at',round(end),[(n,round(a or 0)) for n,a,_ in B][:4])
    for g,p in P.items():
        if g==T: continue
        run=None
        for t in range(int(20),int(end)):
            a,b=at(g,t),at(T,t); y=math.dist(a,b) if a and b else 0; n=len(side.alive[min(t,side.n-1)])
            if y>30 and n:
                if run is None: run=[t,t,y,n,n]
                run[1]=t; run[2]=max(run[2],y); run[4]=n
            elif run:
                if run[1]-run[0]>=3: print(f"  {p['spec']} {run[0]}-{run[1]} s up to {run[2]:.0f} yd, creatures {run[3]}->{run[4]}")
                run=None
    evs=[(r.fs(e['timestamp']),P[e['sourceID']]['spec'],ab.get(e.get('abilityGameID'),'?')) for e in r.events('Casts','Friendlies') if e.get('sourceID') in P and e['type']=='cast' and any(w in (ab.get(e.get('abilityGameID')) or '') for w in ('Offering','offering','Opening','Gather','Supplies','Effigy','Tribute'))]
    print('  uses',[(round(t,1),s,n,len(side.alive[min(int(t),side.n-1)])) for t,s,n in evs if t<end+10])
