# per logged member and turn to a creature in the first gather: did the creature it left die at the turn (+-2 s), and the health rank of the creature it took among the living of its kind
import sys,importlib.util
from collections import defaultdict
from importlib.machinery import SourceFileLoader
from pathlib import Path
T="/home/accoleon/wowmidnight/tools/mplus-compare/"; sys.path.insert(0,T)
l=SourceFileLoader("mc",T+"mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=m; l.exec_module(m)
N={241808:'M',241813:'G',241814:'T',241816:'S',245855:'Spirit'}
tot=defaultdict(int)
for run in sys.argv[1:]:
    ref=m.resolve_ref(run,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); pl=ref.players(); act,_=ref.master()
    HI=130; ev=[]
    for e in ref.events("DamageDone","Friendlies"):
        t=ref.fs(e["timestamp"]); g=e.get("targetID")
        if t<HI and g in act and act[g].get("gameID") in N: ev.append((t,f"{g}.{e.get('targetInstance',0)}",act[g]["gameID"],e))
    hp=defaultdict(list); last={}
    for t,k,en,e in ev:
        last[k]=t
        if e.get("maxHitPoints"): hp[k].append((t,100*e.get("hitPoints",0)/e["maxHitPoints"]))
    ent={k:en for _,k,en,_ in ev}
    at=lambda k,t:next((h for x,h in reversed(hp[k]) if x<=t),None)
    if run==sys.argv[1]: print({x:ev[0][3].get(x) for x in ("hitPoints","maxHitPoints")}, 'events with hp',sum(map(len,hp.values())),'of',len(ev))
    for a,p in pl.items():
        if p['role'] in('tank','healer'): continue
        sw=[(t,k,en) for t,k,en,e in ev if e.get("sourceID")==a and (e.get("abilityGameID") or 0)==1]
        # turns with 3 or more swings
        seq=[]
        for t,k,en in sw:
            if seq and seq[-1][0]==k: seq[-1][3]+=1; seq[-1][2]=t
            else: seq.append([k,t,t,1])
        seq=[s for s in seq if s[3]>=3]; out=[]
        for x,y in zip(seq,seq[1:]):
            if x[0]==y[0]: continue
            dead=last[x[0]]<=y[1]+1.5; living=[k for k in ent if ent[k]==ent[y[0]] and hp[k] and hp[k][0][0]<=y[1] and last[k]>y[1]]
            h=at(y[0],y[1]); r=sorted((at(k,y[1]) or 0) for k in living)
            out.append(f"{y[1]:.0f}s {N[ent[x[0]]]}{'(dead)' if dead else '@%.0f'%(at(x[0],y[1]) or -1)}->{N[ent[y[0]]]}@{h or -1:.0f} of {[round(v) for v in r]}")
            tot['dead' if dead else 'alive']+=1
            if len(r)>1: tot['most' if h==max(r) else 'least' if h==min(r) else 'mid']+=1
        print(run,p['spec'],'; '.join(out))
print(dict(tot))
