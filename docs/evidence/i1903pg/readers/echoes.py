"""Echo drops in the logs: where each marked player stood as the mark ended, with the boss's health; and tank/boss places at each cast."""
import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903pg/tree/docs/evidence/i1903ny/readers")
from logs import *
import collections
for r,k,f in runs({r for r,k in RUNS.items() if k>=22}):
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}; pos=f.positions()
    def at(i,t,w=2.5):
        b=None
        for kk,v in pos.items():
            if kk.split('.')[0]!=str(i): continue
            for x in v:
                if abs(x[0]-t)<=w and (b is None or abs(x[0]-t)<abs(b[0]-t)): b=x
        return b
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        rm=[]
        for typ in("Debuffs",):
            try: ev=f.events(typ,"Friendlies",lo,hi)
            except Exception as x: ev=[]; print(typ,x)
            rm+=[(f.fs(e['timestamp']),e['targetID']) for e in ev if e['abilityGameID']==1242869 and e['type']=='removedebuff']
        if not rm:   # the Maul hits' own positions
            for e in f.events("DamageTaken","Friendlies",lo,hi):
                if e["abilityGameID"]==1242887: rm.append((f.fs(e['timestamp']),e['targetID']))
        groups=collections.OrderedDict()
        for t,i in sorted(rm):
            q=at(i,t); key=round((t-lo)/6)
            if q: groups.setdefault(key,[]).append((round(q[2]),round(-q[1])))
        o=[]
        for key,v in groups.items():
            t=lo+key*6; b=next((q for q in(at(i,t,4) for i in ids) if q),None)
            o.append(f"{t-lo:.0f}s {100*b[4]/b[5] if b else 0:.0f}% boss({b[2]:.0f},{-b[1]:.0f}) {v}" if b else f"{t-lo:.0f}s {v}")
        print(r,' | '.join(o))
