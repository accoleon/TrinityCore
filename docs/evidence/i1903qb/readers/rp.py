import sys
sys.path.insert(0,'r')
import mj,keys
from walks import setup
for d in ("no/p","new/p"):
  for P in mj.load(d):
    if P["lv"]!=20: continue
    o,m,tk,D=setup(P); print("##",d,P["s"],P["route"],"sentinel",m[4],"nal",m[5])
    for e in P["ev"]:
        if e[1] not in(tk,None) or e[2]!="pull" or not m[4] or e[0]<m[4]-150 or e[0]>(m[5] or 2600)+3: continue
        z=e[4]
        if e[3]=="route_pull": print(f"  {e[0]:.0f} route_pull {z['route_pull']} prev {z['previous']} {z['name']} {z['spawn_id']} {z['yd']:.0f}yd pack {z['pack']} added {z.get('added')}")
        if e[3]=="route_skip": print(f"  {e[0]:.0f} SKIP { {k:v for k,v in z.items() if k not in('group','instance_id')} }"[:260])
        if e[3]=="pull" and z.get("result") in("pulling","gave_up"): print(f"  {e[0]:.0f} {z['result']} {z.get('picker')} {z['name']} pack {z.get('pack')} n{z['pull_n']} {z.get('reason','')} at ({e[5]:.0f},{e[6]:.0f}) {z.get('pack_spawns')} {z.get('target_yd') or z.get('distance') or 0:.0f}yd")
