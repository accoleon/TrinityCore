import json,subprocess,sys
from math import floor
Q=[0.92,0.92,0.92,1.11,1.32,1.61,0,0]
A={1:.6,3:.6,5:1,6:.33,7:.72,8:.48,9:.33,10:.33,14:.72,20:1}
W={0:.91,1:1,2:1,3:1,4:.91,5:1,6:1,7:.91,8:1,9:1,10:1,13:.66,15:.66,18:1,19:.66,20:.66}
def rnd(x): return int(floor(x+0.5))
def mx(i):
    d=json.loads(subprocess.check_output(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2","--json","item",str(i)]))
    c,s,t,q,l=d["Item.ClassID"],d["Item.SubclassID"],d["InventoryType"],d["OverallQualityID"],d["ItemLevel"]
    if c not in(2,4): return 0,d
    lp=1.0 if l>28 else 0.966-(28-l)/54
    if c==4:
        if t>20: return 0,d
        return 5*rnd(25*Q[q]*A.get(t,0)*lp),d
    return 5*rnd(18*Q[q]*W.get(s,0)*lp),d
rows=[l.split("\t") for l in open(sys.argv[1]).read().splitlines()[1:]]
cache={};bad=0;n=0;skip=0
for g,e,du in rows:
    e=int(e);du=int(du)
    if e not in cache: cache[e]=mx(e)[0]
    m=cache[e]
    if m==0: skip+=1;continue
    n+=1
    if du<m: bad+=1;print("BELOW",g,e,du,m)
print(f"equipped_checked={n} max0_excluded={skip} below_max={bad}")
