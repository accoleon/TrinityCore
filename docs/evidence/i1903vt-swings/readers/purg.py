import sys, json, os, importlib.machinery, importlib.util, collections
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
base = "/home/accoleon/wowmidnight/docs/reference/mplus"
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
n=0
for dg in os.listdir(base):
  if not os.path.isdir(f"{base}/{dg}"): continue
  for f in sorted(os.listdir(f"{base}/{dg}")):
    i=f[:-5]
    if not f.endswith(".json") or not i.isdigit(): continue
    try:
        r=MC.resolve_ref(i,cache); pl=r.players()
        dk=[a for a,p in pl.items() if p["spec"]=="DeathKnight-Blood"]
        if not dk: continue
        cov=r.coverage(); n+=1
        hits=[]
        for T,H in (("DamageTaken","Friendlies"),("Healing","Friendlies"),("Debuffs","Friendlies"),("Buffs","Friendlies")):
            for e in r.events(T,H,check=False,extra_ok=True):
                if (e.get("abilityGameID") in (116888,123982,114556) or e.get("extraAbilityGameID") in (116888,) or '116888' in str(e.get('buffs',''))) : hits.append((round(r.fs(e["timestamp"]),1),T,e["type"],e.get("abilityGameID"),e.get("extraAbilityGameID"),e.get("amount"),e.get("absorbed"),e.get("hitPoints")))
        hits.sort(); print(dg,i,r.record["mythic_level"],"blood",len(hits),{k[0] for k in cov}, hits[:int(sys.argv[1])])
    except (Exception,SystemExit) as x: print(dg,i,type(x).__name__,str(x)[:80]) if 'no Warcraft' not in str(x) else None
print(n)
