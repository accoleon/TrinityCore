from lib import *
M=defaultdict(Counter); sch={}
for x,lv in RUNS.items():
    r=ref(x); act,ab=r.master()
    for e in r.events("DamageTaken","Friendlies",check=False):
        if act.get(e.get('sourceID'),{}).get('type')=='NPC' and e.get('abilityGameID') not in(1,None): M[(e['abilityGameID'],ab.get(e['abilityGameID']))][e.get('hitType')]+=1
tot=Counter()
for k,c in sorted(M.items(),key=lambda z:-sum(z[1].values())): 
    if c[0] or sum(c.values())>300: print(k,dict(c))
