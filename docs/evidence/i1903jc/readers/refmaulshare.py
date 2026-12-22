# Echoing Maul on its bearers in the stored kills: share of the unmitigated hit taken, by spec, and the member's own defensive casts in the 8 s before
import json,glob,os,collections as C,statistics as S
os.chdir(os.path.dirname(os.path.abspath(__file__)))
R=C.defaultdict(list); first=True
for f in sorted(glob.glob("ref/*.json")):
    d=json.load(open(f)); k=d["key"]
    if first: print({a:(type(b).__name__,len(b) if hasattr(b,'__len__') else b) for a,b in d.items()}); first=False
    if k<18: continue
    sp={s["actor_id"]:s for s in d["specs"]}
    for e in d["taken"]:
        if e["type"]!="damage" or e.get("targetID") not in sp or e["abilityGameID"]!=1242887 or not e.get("unmitigatedAmount"): continue
        s=sp[e["targetID"]]; t=e.get("amount",0)+(e.get("absorbed") or 0)
        R[s["spec"]].append((round(t/e["unmitigatedAmount"],2),e.get("buffs","")))
for k,v in sorted(R.items()): print(k,len(v),sorted(a for a,b in v)); 
print(next(iter(R.values()))[:3])
