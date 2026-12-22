from lib import *
import pickle
out=[]; miss=Counter(); meta={}
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<16: continue
    r=ref(x); act,ab=r.master(); pl=r.players()
    S={aid for aid,a in act.items() if a.get('gameID')==245855}
    dt=r.events("DamageTaken","Friendlies",check=False)
    ca=r.events("Casts","Enemies",check=False); cf=r.events("Casts","Friendlies",check=False)
    he=r.events("Healing","Friendlies",check=False); de=r.events("Deaths","Friendlies",check=False); dE=r.events("Deaths","Enemies",check=False)
    for e in dt:
        if e.get('sourceID') in act and act[e['sourceID']].get('type')=='NPC' and e.get('abilityGameID')!=1: miss[e.get('hitType')]+=1
    casts=[e for e in ca if e.get('sourceID') in S and e.get('abilityGameID')==1238687 and e['type']=='cast']
    spawn=defaultdict(list)
    for e in dt+ca:
        if e.get('sourceID') in S: spawn[e.get('sourceInstance') or 0].append(e['timestamp'])
    for e in r.events("DamageTaken","Enemies",check=False):
        if e.get('targetID') in S: spawn[e.get('targetInstance') or 0].append(e['timestamp'])
    meta[x]=dict(lv=lv,spirits={k:(round(r.fs(min(v)),1),round(r.fs(max(v)),1)) for k,v in spawn.items()},feasts=[(round(r.fs(e['timestamp']),1),e.get('sourceInstance')) for e in casts],deaths=[(round(r.fs(e['timestamp']),1),e.get('targetID'),e.get('killingAbilityGameID')) for e in de if e.get('targetID') in pl])
    for c in casts:
        t0=c['timestamp']+1000
        for p,i in pl.items():
            out.append(dict(run=x,lv=lv,t0=t0,ts=r.fs(t0),p=p,spec=i['spec'],role=i['role'],
              dmg=[e for e in dt if e.get('targetID')==p and t0-6000<=e['timestamp']<=t0+8000],
              heal=[e for e in he if e.get('targetID')==p and t0-6000<=e['timestamp']<=t0+8000],
              casts=[(round((e['timestamp']-t0)/1000,1),ab.get(e['abilityGameID']),e['abilityGameID'],e.get('targetID')) for e in cf if e.get('sourceID')==p and e['type']=='cast' and t0-8000<=e['timestamp']<=t0+6000]))
    print(x,meta[x],flush=True)
print('npc spell hitTypes',miss)
pickle.dump((out,meta),open('ref_feast.pkl','wb'))
