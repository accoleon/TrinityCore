"""logway.py: log 22980036 second by second: the first blow, last blow and death of every spawn, the casts at the objects, Bloodlust,
Death Grip, stealth and shroud casts, the tank's way at the gathers. Run with uv and click (the mplus-ref module)."""
import sys,types,importlib.machinery,importlib.util
from pathlib import Path
R=Path('/home/accoleon/wowmidnight')
sys.path[:0]=[str(R/'tools/mplus-ref'),str(R/'tools/lib')]
l=importlib.machinery.SourceFileLoader('mr',str(R/'tools/mplus-ref/mplus-ref')); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mr',l)); sys.modules['mr']=m; l.exec_module(m)
cdg=m.load_tool("compile_dungeon_guide",R/"tools/dungeon-guide/compile_dungeon_guide.py"); mpc=m.load_tool("mplus_compare",m.COMPARE)
ref=mpc.resolve_ref('22980036',mpc.WclCache(m.runtime_root()/"cache"/"warcraftlogs"))
spawns=m.map_spawns(cdg,2825,None,None) if len(sys.argv)<2 else None
cr=m.creatures_of(mpc,ref); log=m.corridor_log(mpc,ref,'x',spawns,cr)
act,sp=ref.master(); pl=ref.players()
print("== first blows, spawn, where first seen, died")
for s,c in sorted(log.spawn.items(),key=lambda x:x[1].t):
    print(f"{c.t:7.1f} {s} {act[int(c.key.split('.')[0])]['name']} ({c.x:.0f},{c.y:.0f}) last {c.last:.0f} died {c.died and round(c.died)}")
print("== casts")
W={114018,231600,1239490,1239001,1271538,2825,32182,49576,1856,1784}
for e in ref.events("Casts","Friendlies",check=False):
    if e['type']=='cast' and e.get('sourceID') in pl:
        t=ref.fs(e['timestamp'])
        if e['abilityGameID'] in W or 1033<t<1100: print(f"{t:7.1f} {pl[e['sourceID']]['spec']} {sp.get(e['abilityGameID'])} {e['abilityGameID']}")
print("== tank way"); last=-9
for t,x,y in log.track:
    if (t<140 or 440<t<500 or 550<t<640 or 700<t<750 or 1030<t<1180) and t-last>=1.5: print(f"{t:.0f}:({x:.0f},{y:.0f})",end=' '); last=t
print("\n== at the stairs: casts with targets")
inv={c.key:s for s,c in log.spawn.items()}
for e in ref.events("Casts","Friendlies",check=False):
    if e['type']=='cast' and e['abilityGameID'] in (6770,1022,58984,114018,1725,2983,33891,20066,853,115750,51514,31224):
        t=ref.fs(e['timestamp']); tg=e.get('targetID'); k=f"{tg}.{e.get('targetInstance',0)}"
        print(f"{t:7.1f} {pl[e['sourceID']]['spec']} {sp.get(e['abilityGameID'])} -> {act.get(tg,{}).get('name') if tg not in pl else pl[tg]['spec']} {k} {inv.get(k)}")
