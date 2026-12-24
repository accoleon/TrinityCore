"""winddmg.py: the logs' snow-field creatures by when they join (named), first 60 s."""
import importlib.machinery,importlib.util,collections
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,ab=r.master(); f={}; r.positions()
    for e in m.ref_damage_events(r,0,None):
        a=ac.get(e.get("targetID"),{})
        if a.get("type")!="Player" and e.get("targetID") not in p and not a.get("petOwner"): f.setdefault((e["targetID"],e.get("targetInstance",0)),r.fs(e["timestamp"]))
    t0=min(t for k,t in f.items() if ac.get(k[0],{}).get("gameID") in (241872,241874,241876,241911)); o=collections.defaultdict(list)
    n=0
    for k,t in sorted(f.items(),key=lambda x:x[1]):
        if -10<t-t0<=60: 
            s=r.near(f"{k[0]}.{k[1]}",t,3); o[round((t-t0)/3)*3].append(ac.get(k[0],{}).get("name","?")+(f"({s[2]:.0f},{-s[1]:.0f})" if s else "")); n+=ac.get(k[0],{}).get("gameID") in (241872,241874,241876,241911)
    print("==",rid,"snow-field creatures by +60:",n,"all",sum(map(len,o.values())))
    for t in sorted(o): print(f"  {t:+d}",", ".join(o[t]))
