import importlib.machinery,importlib.util,sys,collections,statistics as st
p="/home/accoleon/wowmidnight/.claude/worktrees/focusguide/tools/mplus-compare/mplus-compare"
l=importlib.machinery.SourceFileLoader("mc",p); s=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(s); sys.modules["mc"]=m; l.exec_module(m)
c=m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,c); ac,ab=r.master()
    print(rid,[x["spec"] for x in r.players().values()])
    d=[]
    for e in r.events("Casts","Enemies",check=False):
        if e.get("abilityGameID") in (1240280,1241463): d.append((round(r.fs(e["timestamp"]),1),e["type"],e["abilityGameID"],e.get("sourceID"),e.get("sourceInstance")))
    print(d[:14])
