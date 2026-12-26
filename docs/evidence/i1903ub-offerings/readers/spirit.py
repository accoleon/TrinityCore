"""spirit.py: how near the logs' members come to the Spirit of Hunger 11000593 beside the salmon pool 11000498 that nobody fights, before the boss."""
from track import *
cdg=m.load_tool("compile_dungeon_guide",R/"tools/dungeon-guide/compile_dungeon_guide.py")
spawns=m.map_spawns(cdg,2825,None,None)
S=(4249,-5166)
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); cr=m.creatures_of(mpc,r); log=m.corridor_log(mpc,r,'x',spawns,cr); tr=m.cor.tracks(r)
    except Exception as e: print(rid,'ERR',str(e)[:80]); continue
    boss=log.spawn[11000640].t if 11000640 in log.spawn else 250
    f=log.spawn.get(11000593)
    v=sorted((math.hypot(q[1]-S[0],q[2]-S[1]),q[0],pl[p]['spec'][:12],q[1],q[2]) for p,s in tr.items() for q in s if q[0]<(f.t if f else boss))[:400]
    out=[]; seen=set()
    for d,t,s,x,y in v:
        if (s) in seen: continue
        seen.add(s); out.append(f"{s} {d:.0f}yd at {t:.0f} ({x:.0f},{y:.0f})")
    print(rid,'fought' if f else 'not fought', f and round(f.t),'; '.join(out[:4]))
