import sys
from lib import *
D={"Fortifying Brew","Healing Tide Totem","Spirit Link Totem","Rallying Cry","Astral Shift","Die by the Sword","Survival Instincts","Barkskin","Feint","Evasion","Cloak of Shadows","Ascendance","Crimson Vial","Spell Reflection"}
q=db(sys.argv[1])
def row(s,x):
    L=collections.defaultdict(list)
    for t,w,ab,_,own in sorted(s.casts):
        n=s.name(ab)
        if t<130 and own and (n in D or "Health Potion" in n) and (not L[(w,n)] or t-x-L[(w,n)][-1]>2): L[(w,n)].append(round(t-x))
    return {f"{w[:4]} {n}":v for (w,n),v in sorted(L.items())}
for r in ("26582959","26019547"): print("LOG",r,"stand 31, seconds after the stand:",row(refside(r),31))
for (k,) in q.execute("select id from keystone_run order by id").fetchall():
    s=ourside(k,sys.argv[1]); y=q.execute("select t,json_extract(payload,'$.chain') from event_row where instance_id=? and type='chain' and json_extract(payload,'$.result')='stand' order by t limit 1",(s.inst,)).fetchone(); x=(y[0]-s.start)/1000
    print("OURS",k,"route",y[1],"stand",round(x),row(s,x)); print("     deaths after stand",[(round(t-x),w[:4]) for t,w in sorted(s.death) if t<130])
