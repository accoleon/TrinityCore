"""totemlogs.py: the same for the stored logs (run with the interpreter of tools/mplus-compare)."""
from logbase import *
H=0;life=[];six=[];T=0;n=0;D=[]
for run in RUNS:
    try: L=Log(run); ev=[e for e in L.ev('DamageTaken','Friendlies',None,None) if e.get('abilityGameID')==1246825 and e.get('targetID') in L.pl]
    except Exception as x: print(run,repr(x)[:60]); continue
    n+=1;H+=len(ev);by=collections.defaultdict(list);per=collections.defaultdict(list)
    for e in ev: by[e['sourceID'],e.get('sourceInstance')].append(L.t(e)); per[e['targetID']].append(L.t(e))
    T+=len(by);life+=[b[-1]-b[0]+.25 for b in by.values()]
    for m,ts in per.items():
        ts.sort()
        for t in ts: six.append((sum(1 for q in ts if t-6<q<=t),run,round(t,1),L.spec(m)))
life.sort();six.sort(reverse=True);q=lambda a,p:round(a[int(p*(len(a)-1))],1)
print('logs',n,'hits a key',round(H/n,1),'totems a key',round(T/n,1),'hits a totem',round(H/T,1),'first to last hit s',q(life,.5),q(life,.9),q(life,1),'most on one in 6 s',six[:6])
