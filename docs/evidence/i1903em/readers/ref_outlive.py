"""Effigies still acting after a Spirit death: per Spirit death, which Effigies of that Spirit (last 1238760 cast before each Effigy's first event) act later."""
from lib import *
n=0;late=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x); act,ab=r.master()
    E={a for a,v in act.items() if v.get('gameID')==245567}; S={a for a,v in act.items() if v.get('gameID')==245855}
    de=r.events("DamageTaken","Enemies",check=False); ca=r.events("Casts","Enemies",check=False); dE=r.events("Deaths","Enemies",check=False)
    summ=[e for e in ca if e.get('sourceID') in S and e.get('abilityGameID')==1238760 and e['type']=='cast']
    dead={(e.get('targetInstance') or 1):e['timestamp'] for e in dE if e.get('targetID') in S}
    ev=defaultdict(list); kill={(e.get('targetInstance') or 1):e['timestamp'] for e in dE if e.get('targetID') in E}
    for e in de:
        if e.get('targetID') in E: ev[e.get('targetInstance') or 1].append(e['timestamp'])
    for e in ca:
        if e.get('sourceID') in E: ev[e.get('sourceInstance') or 1].append(e['timestamp'])
    for u,v in ev.items():
        c=[e for e in summ if e['timestamp']<=min(v)+300]
        if not c: continue
        t=max(e['timestamp'] for e in c); own={e.get('sourceInstance') or 1 for e in c if t-e['timestamp']<700}
        d=[dead[o] for o in own if o in dead]
        if not d: continue
        n+=1; last=kill.get(u,max(v))
        if last>max(d)+300: late.append((x,u,sorted(own),round((last-max(d))/1000,1),'killed' if u in kill else 'last event'))
print('Effigies whose Spirit died',n,'acting after its death',late)
