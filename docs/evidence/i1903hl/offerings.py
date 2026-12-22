"""offerings of every stored log: s, spec, spell, what the party fought then, the member's break from its own casts on enemies, distance to the tank"""
import sys,math;sys.path.insert(0,'/tmp/gs')
from lib import *
import traceback,bisect
names={}
for x,l in sorted(RUNS.items(),key=lambda a:-a[1]):
    try: r=ref(x)
    except Exception as e: print(x,l,'no ref',str(e)[:80]);continue
    try:
        act,ab=r.master();pl=r.players()
        C=r.events("Casts","Friendlies",check=False)
    except Exception as e: print('==',x,'+%d'%l,'no casts',repr(e)[:90]);continue
    nm=lambda i:(ab.get(i) or {}).get('name') if isinstance(ab.get(i),dict) else ab.get(i)
    off=[e for e in C if (e.get('type')=='cast' or 'Appl' in (nm(e['abilityGameID']) or '') ) and (nm(e['abilityGameID']) or '').startswith(('Gather Berr','Gather Appl','Placing Off','Fishing','Gather Fish','Gather Salm','Catch','Gather','Salmon'))]
    own={a:v.get("petOwner") for a,v in act.items() if v.get("petOwner")}
    npc=lambda i:act.get(i,{}).get("type")=="NPC" and not own.get(i)
    try: DT=r.events("DamageTaken","Enemies",check=False)
    except Exception: DT=[]
    dm=[(r.fs(e['timestamp']),own.get(e.get('sourceID'),e.get('sourceID')),(e.get('targetID'),e.get('targetInstance') or 0)) for e in DT if npc(e.get('targetID'))]
    dm.sort(key=lambda z:z[0]);T=[z[0] for z in dm]
    try: pos=r.positions()
    except Exception: pos={}
    tank=(r.by_role("tank") or [None])[0]
    print('==',x,'+%d'%l,'casts',len(C),'dmg',len(dm),'pos',len(pos),'offerings',len(off))
    for e in off:
        t=r.fs(e['timestamp']);s=e['sourceID'];p=pl.get(s)
        sp=p.get('spec') if isinstance(p,dict) else p
        a,b=bisect.bisect(T,t-6),bisect.bisect(T,t+3)
        crowd={z[2] for z in dm[a:b]}
        mine=[z[0] for z in dm if z[1]==s]
        i=bisect.bisect(mine,t);last=mine[i-1] if i else None;nxt=mine[i] if i<len(mine) else None
        d=None
        if tank and pos:
            m=r.near(f"{s}.0",t,3);q=r.near(f"{tank}.0",t,3)
            if m and q:d=math.dist(m[1:3],q[1:3])
        print('  %6.1f %-14s %-16s %-5s %s | party fights %2d | own dmg -%s +%s | tank %s yd'%(t,str(sp)[:14],nm(e["abilityGameID"]),e.get("type")[:5],"T" if s==tank else ' ',len(crowd),'%.0f'%(t-last) if last else '-','%.0f'%(nxt-t) if nxt else '-','%.0f'%d if d is not None else '-'))
