"""refdef.py: the log tank's health during the draw (0 to +50 s): lowest, seconds below 45 %, how long each fall lasts, its damage per second of maximum health, defensives up at each fall. Then the party's damage per 10 s."""
import importlib.machinery,importlib.util,collections
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
SN=(241872,241874,241876,241911)
DEF=("Barkskin","Survival Instincts","Frenzied Regeneration","Ironfur","Incarnation: Guardian of Ursoc","Rage of the Sleeper","Vampiric Blood","Dancing Rune Weapon","Icebound Fortitude","Lichborne","Bone Shield","Anti-Magic Shell","Celestial Infusion","Fortifying Brew","Invoke Niuzao, the Black Ox","Blessing of Sacrifice","Ironbark","Pain Suppression","Life Cocoon","Lunar Beam","Rune of Hysteria","Coagulopathy","Earth Shield")
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,ab=r.master(); r.positions()
    tk=[k for k,v in p.items() if v["spec"].split("-")[1] in("Blood","Guardian","Brewmaster")][0]; first={}; dm=[]
    ow=r.owner()
    for e in m.ref_damage_events(r,0,None):
        if ac.get(e.get("targetID"),{}).get("type")=="Player": continue
        if ac.get(e.get("targetID"),{}).get("gameID") in SN: first.setdefault((e["targetID"],e.get("targetInstance",0)),r.fs(e["timestamp"]))
        if e["type"]=="damage" and (e.get("sourceID") in p or e.get("sourceID") in ow) and e.get("targetID") not in p: dm.append((r.fs(e["timestamp"]),e.get("amount",0)+e.get("absorbed",0)))
    t0=min(first.values()); hp=[(x[0]-t0,100*x[4]/max(1,x[5])) for x in (r.positions().get(f"{tk}.0") or r.positions().get(str(tk))) if 0<=x[0]-t0<=50 and x[5]]
    au=m.ref_auras(r,t0-30,t0+60).get(tk,{})
    falls=[]; lo=None
    for t,h in hp:
        if h<45: lo=lo if lo else [t,t,h]; lo[1]=t; lo[2]=min(lo[2],h)
        elif lo: falls.append((round(lo[0],1),round(t-lo[0],1),round(lo[2]))); lo=None
    print("==",rid,p[tk]["spec"],"lowest",round(min(h for _,h in hp)),"% falls below 45 % (at, lasts, lowest)",falls)
    spans=[]
    for s,rows in au.items():
        n=ab.get(s,str(s))
        if n in DEF:
            on=None
            for t,k,_ in rows:
                if k=="on": on=t
                elif k=="off": spans.append((n,round((on or t0-30)-t0),round(t-t0))); on=None
            if on: spans.append((n,round(on-t0),60))
    print("   up:",sorted((x for x in spans if x[2]>0 and x[1]<50 and x[0] not in("Ironfur",)),key=lambda x:x[1])[:30])
    tkn=collections.Counter()
    for e in r.events("DamageTaken","Friendlies",t0,t0+50,check=False):
        if e.get("targetID")==tk and e["type"]=="damage": tkn[ab.get(e.get("abilityGameID"),"?")]+=e.get("amount",0)
    print("   taken (k):",[(k,round(v/1e3)) for k,v in tkn.most_common(6)],"max hp k",round(max(x[5] for x in r.positions().get(f"{tk}.0") or r.positions().get(str(tk)))/1e3))
    print("   party M/s per 10 s:"," ".join(f"{sum(a for t,a in dm if d<=t-t0<d+10)/1e7:.2f}" for d in range(0,90,10)))
    import statistics as st
    print("   max hp k: median 0-50 s",round(st.median(x[5] for x in (r.positions().get(f"{tk}.0") or r.positions().get(str(tk))) if 0<=x[0]-t0<=50 and x[5])/1e3))
