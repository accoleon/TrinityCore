import importlib.machinery, importlib.util, sys, statistics as st
from collections import defaultdict,Counter
loader = importlib.machinery.SourceFileLoader("mpc", "/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare")
spec = importlib.util.spec_from_loader("mpc", loader); mpc = importlib.util.module_from_spec(spec); sys.modules["mpc"] = mpc
loader.exec_module(mpc)
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
pl = ref.players(); feral = [a for a, p in pl.items() if p["spec"] == "Druid-Feral"][0]
ev=[e for e in mpc.ref_damage_events(ref,0,1646) if e.get('sourceID')==feral and e['type']=='damage']
print({k:v for k,v in ev[500].items()})
# at one timestamp, all Rip ticks (same PW) on targets with DW vs without: DW known from its ticks +-2.1 s
dw=defaultdict(list)
for e in ev:
    if e['abilityGameID']==441812: dw[(e['targetID'],e.get('targetInstance',0))].append(ref.fs(e['timestamp']))
import bisect
for sp in (1079,155722,1244079,391356):
  groups=defaultdict(lambda:([],[]))
  for e in ev:
    if e['abilityGameID']!=sp or not e.get('tick') : continue
    g=(e['targetID'],e.get('targetInstance',0));t=ref.fs(e['timestamp'])
    if e.get('hitType')==2: continue
    un=e.get('unmitigatedAmount') or e['amount']
    L=dw[g]; i=bisect.bisect_left(L,t)
    has = i<len(L) and L[i]-t<=2.05 and i>0 and t-L[i-1]<=2.05
    no = (i>=len(L) or L[i]-t>4) and (i==0 or t-L[i-1]>4)
    if has: groups[(round(t,1))][0].append((e['targetID'],e['amount']+e.get('absorbed',0),un))
    elif no: groups[(round(t,1))][1].append((e['targetID'],e['amount']+e.get('absorbed',0),un))
  r=[];r2=[]
  for a,b in groups.values():
    for i in set(x[0] for x in a)&set(x[0] for x in b):
        r.append(st.median(x[1] for x in a if x[0]==i)/st.median(x[1] for x in b if x[0]==i))
        r2.append(st.median(x[2] for x in a if x[0]==i)/st.median(x[2] for x in b if x[0]==i))
  if r: print(sp,len(r),'amount ratio median',round(st.median(r),3),'hist',Counter(round(x,2) for x in r).most_common(8),'unmitigated',round(st.median(r2),3))
