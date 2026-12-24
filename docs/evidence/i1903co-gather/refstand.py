import importlib.machinery,importlib.util,math,sys
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
SN=(241872,241874,241876,241911)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,ab=r.master(); r.positions()
    G=lambda k,t:r.near(f"{k}.0",t,2) or r.near(str(k),t,2)
    tk=[k for k,v in p.items() if v["spec"].split("-")[1] in("Blood","Guardian","Brewmaster","Vengeance","Protection")][0]
    first={}
    for e in m.ref_damage_events(r,0,None):
        a=ac.get(e.get("targetID"),{})
        if e.get("targetID") in p or a.get("type")=="Player" or a.get("petOwner"): continue
        first.setdefault((e["targetID"],e.get("targetInstance",0)),r.fs(e["timestamp"]))
    t0=min(t for k,t in first.items() if ac.get(k[0],{}).get("gameID") in SN)
    print("==",rid,p[tk]["spec"],"t0",round(t0))
    o=[]
    for d in range(18,111,3):
        a=G(tk,t0+d)
        if a: o.append(f"{d:+d}({a[2]:.0f},{-a[1]:.0f})")
    print("  "," ".join(o))
