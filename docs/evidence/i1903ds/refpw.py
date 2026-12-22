import importlib.machinery, importlib.util, sys
from collections import defaultdict,Counter
loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
pl = ref.players(); feral = [a for a, p in pl.items() if p["spec"] == "Druid-Feral"][0]
hi=1646
for h in (1646,900,600,400,270.003):
    try: ev=mpc.ref_damage_events(ref,0,h); hi=h; break
    except SystemExit as e: pass
    except Exception as e: pass
print('window',hi)
pw=defaultdict(list);tk=defaultdict(list);last=defaultdict(float)
for e in ev:
    if e.get('sourceID')!=feral or e['type']!='damage': continue
    g=(e['targetID'],e.get('targetInstance',0));t=ref.fs(e['timestamp']);last[g]=t
    if e['abilityGameID']==285381: pw[g].append(t)
    if e['abilityGameID']==1079: tk[g].append(t)
out=[];iv=[]
allpw=sorted({round(x) for v in pw.values() for x in v})
print('PW times',allpw)
for g,P in pw.items():
    for i,t in enumerate(P):
        if any(t-3<x<t for x in tk[g]): continue
        nx=P[i+1] if i+1<len(P) else 1e9
        k=[x for x in tk[g] if t<=x<min(nx,t+20)]
        if len(k)<2: continue
        out.append((round(t,1),round(k[-1]-t,2),len(k),round(min(nx,999)-t,1),round(last[g]-t,1)))
print(sorted(set(out),key=lambda r:-r[1])[:60])
