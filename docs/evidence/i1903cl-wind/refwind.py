"""refwind.py: the first Harsh Winds of the snow field in the reference logs: who stands where, health, creatures held, defensives up, and the tank's way after."""
import importlib.machinery,importlib.util,math,collections,sys,statistics as st
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
E=[(4423.1,-5575.2,6.3,5.2),(4402.7,-5531.5,4.1,4.4),(4423.1,-5506.5,9.4,9.2),(4517.7,-5538.7,11.7,9.0),(4499.0,-5533.3,10.4,14.8),(4523.4,-5498.2,9.6,9.2),(4533.6,-5515.9,7.1,12.1),(4456.5,-5457.8,8.3,7.3),(4467.9,-5394.1,5.3,4.9),(4488.1,-5344.6,3.6,3.5),(4539.8,-5375.1,16.9,6.5)]
def place(x,y):
    if x<4369: return "west"
    for i,(a,b,c,d) in enumerate(E,1):
        if ((x-a)/(c+1))**2+((y-b)/(d+1))**2<=1: return f"shelter{i}"
    return "open"
SN=(241872,241874,241876,241911)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,ab=r.master(); r.positions()
    G=lambda k,t:r.near(f"{k}.0",t,2) or r.near(str(k),t,2)
    tk=[k for k,v in p.items() if v["spec"].split("-")[1] in("Blood","Guardian","Brewmaster","Vengeance","Protection")][0]
    first,last={},{}
    for e in m.ref_damage_events(r,0,None):
        a=ac.get(e.get("targetID"),{})
        if e.get("targetID") in p or a.get("type")=="Player" or a.get("petOwner"): continue
        k=(e["targetID"],e.get("targetInstance",0)); t=r.fs(e["timestamp"]); first.setdefault(k,t); last[k]=t
    snow=[k for k in first if ac.get(k[0],{}).get("gameID") in SN]; t0=min(first[k] for k in snow)
    w=collections.defaultdict(list)
    for dt,h in (("DamageTaken","Friendlies"),("Buffs","Friendlies"),("Debuffs","Friendlies")):
        try:
            for e in r.events(dt,h,t0-60,t0+130,check=False):
                if e.get("abilityGameID") in (1252825,1233904): w[(dt,e["abilityGameID"],e["type"],e.get("targetID"))].append(round(r.fs(e["timestamp"])-t0,1))
        except Exception as x: print("  none",dt,x)
    print("==",rid,p[tk]["spec"],"t0",round(t0),"joins",sorted(round(first[k]-t0) for k in first if -20<first[k]-t0<130))
    for k,v in sorted(w.items(),key=str): print("  ",k[0],k[1],k[2],p.get(k[3],{}).get("spec"),v[:24])
    alive=lambda t:sum(first[k]<=t0+t<=last[k] for k in first)
    for d in range(-6,76,3):
        a=G(tk,t0+d); o=[f"{p[k]['spec'].split('-')[1][:5]} {place(b[2],-b[1])} {math.dist(a[1:3],b[1:3]):.0f}y {100*b[4]/max(1,b[5]):.0f}%" for k in p if k!=tk for b in[G(k,t0+d)] if b and a]
        if a: print(f"  {d:+d} tank ({a[2]:.0f},{-a[1]:.0f}) {place(a[2],-a[1])} hp {100*a[4]/max(1,a[5]):.0f}% held {alive(d)} | "+"; ".join(o))
    by=collections.defaultdict(list)
    for e in r.events("Casts","Friendlies",t0-10,t0+75,check=False):
        if e.get("sourceID")==tk and e["type"]=="cast": by[ab.get(e["abilityGameID"],e["abilityGameID"])].append(round(r.fs(e["timestamp"])-t0))
    print("  tank casts",{k:v for k,v in by.items() if len(v)<=6 and k!="Melee"})
