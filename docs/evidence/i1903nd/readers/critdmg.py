"""critdmg.py: critical share per damaging spell of the logged run with the client data's DefenseType and Can't Crit attribute (reads the Warcraft Logs cache through ref.py; run with uv --with click)."""
import sys,re,subprocess,collections as C
sys.argv=['x']; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers')
import ref
m,r=ref.fight(); pl=r.players(); own=r.owner(); sp={i:p["spec"].split("-")[1] for i,p in pl.items()}
W="/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
g=lambda t,s,f: next(iter(re.findall(rf"\b{f}=(\d+)",subprocess.run([W,"find",t,"--where",f"SpellID={s}"],capture_output=True,text=True).stdout)),0)
c=C.defaultdict(lambda:[0,0])
for e in r.events("DamageDone"):
    w=sp.get(e.get("sourceID")) or sp.get(own.get(e.get("sourceID")))
    if e["type"]=="damage" and w and e.get("targetID") not in pl: k=(w,e["abilityGameID"],bool(e.get("tick"))); c[k][0]+=1; c[k][1]+=e.get("hitType")==2
for (w,s,t),(n,k) in sorted(c.items(),key=lambda x:(x[0][0],-x[1][0])):
    if n>=40 and s>1:
        d=int(g("SpellCategories",s,"DefenseType"))
        if d==0: print(w,s,"tick" if t else "hit",n,f"{100*k/n:.0f} % critical","can't crit" if int(g("SpellMisc",s,"Attributes2"))&0x20000000 else "")
