"""Each Stormbound Mystic of the +20 logs, from its first event until it stands by the tank or dies: distances to the tank and the members, its casts and what stopped them, the members' casts on it."""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
import pickle
SEL=sys.argv[1:] or LOGS
OUT=[]
for L in SEL:
    r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master(); P=r.positions()
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or str(a)
    ec=[e for e in r.events('Casts','Enemies',check=False)]; fc=list(r.events('Casts','Friendlies',check=False)); iv=list(r.events('Interrupts','Friendlies',check=False))
    tk=next(g for g,p in pl.items() if p['role']=='tank')
    my={i for i,a in act.items() if (a.get('gameID') or a.get('game_id'))==245139}
    keys=sorted(k for k in P if int(str(k).split('.')[0]) in my) if P else []
    def at(k,s,tol=3):
        p=P.get(k) or []; i=bisect.bisect_left(p,[s]); c=[x for x in p[max(0,i-1):i+1] if abs(x[0]-s)<=tol]
        return min(c,key=lambda x:abs(x[0]-s)) if c else None
    for k in keys:
        a,b=k.split('.'); a=int(a);b=int(b); p=P[k]; ev=[]
        T0=min([x[0] for x in p]+[r.fs(e['timestamp']) for e in ec if e['sourceID']==a and e.get('sourceInstance',0)==b]); TE=max(x[0] for x in p)
        c0=p[0]
        print(f"\n## {L} {k} first {T0:.1f} last {TE:.1f} at ({c0[1]:.0f},{c0[2]:.0f}) tank {pl[tk].get('spec')}")
        for e in ec:
            if e['sourceID']==a and e.get('sourceInstance',0)==b: ev.append((r.fs(e['timestamp']),'  M '+e['type']+' '+nm(e['abilityGameID'])))
        for e in iv:
            if e.get('targetID')==a and e.get('targetInstance',0)==b: ev.append((r.fs(e['timestamp']),f"  INT {(pl.get(e['sourceID']) or {}).get('spec')} {nm(e['abilityGameID'])} of {nm(e.get('extraAbilityGameID'))}"))
        for e in fc:
            if e.get('targetID')==a and e.get('targetInstance',0)==b and e['type']=='cast' and nm(e['abilityGameID']) in('Death Grip','Provoke','Growl','Moonfire','Storm Bolt','Leap of Faith','Paralysis','Hammer of Justice','Leg Sweep','Asphyxiate','Dark Command','Taunt','Kidney Shot','Mind Freeze','Pummel','Wind Shear','Kick','Counterspell','Spear Hand Strike','Rebuke','Charge','Shadowstep','Grapple Weapon','Hand of Reckoning'):
                ev.append((r.fs(e['timestamp']),f"  ON {(pl.get(e['sourceID']) or {}).get('spec')} {nm(e['abilityGameID'])}"))
        ev.sort()
        s=T0; row=[]
        while s<min(TE,T0+40):
            c=at(k,s); t=at(f'{tk}.0',s)
            o=[round(math.hypot(c[1]-z[1],c[2]-z[2])) if c and z else None for g in pl if g!=tk for z in[at(f'{g}.0',s)]]
            row.append((round(s-T0),round(math.hypot(c[1]-t[1],c[2]-t[2])) if c and t else None,o,(round(c[1]),round(c[2])) if c else None)); s+=2
        print('  dist(tank,members)',' '.join(f"{a_}s:{b_}{o_}@{c_}" for a_,b_,o_,c_ in row[:16]))
        for t,x in ev:
            if t<T0+32: print(f'   {t-T0:.1f}{x}')
