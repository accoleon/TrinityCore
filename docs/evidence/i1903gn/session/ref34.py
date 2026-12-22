from lib import *
import statistics as st,json
r=ref([x for x,l in RUNS.items() if x.startswith('26582959')][0]); act,ab=r.master(); pl=r.players()
S={a for a,v in act.items() if v.get('gameID')==245855}; Ef={a for a,v in act.items() if v.get('gameID')==245567}
owner={a:v.get('petOwner') for a,v in act.items() if v.get('petOwner')}
de=r.events("DamageTaken","Enemies",check=False); cf=r.events("Casts","Friendlies",check=False)
t0=min(e['timestamp'] for e in de if e.get('targetID') in S); 
out={}
for a,b in((0,17),(17,34),(0,34)):
    tot=defaultdict(Counter); al=defaultdict(set)
    for e in de:
        t=(e['timestamp']-t0)/1000
        if not a<=t<b or 'targetID' not in e: continue
        s=owner.get(e.get('sourceID'),e.get('sourceID'))
        if s not in pl: continue
        s=pl[s]['spec'].split('-')[-1]; tot[s]['Spirit' if e['targetID'] in S else 'Effigy' if e['targetID'] in Ef else 'rest']+=e.get('amount',0)+e.get('absorbed',0); al[int(t)].add((e['targetID'],e.get('targetInstance') or 1))
    print('ref window',a,b,'enemies/s',round(st.mean(len(v) for v in al.values()),1),{s:('%.0fk/s'%(sum(c.values())/(b-a)/1e3),'Spirit %.0f%% = %.0fk/s'%(100*c['Spirit']/sum(c.values()),c['Spirit']/(b-a)/1e3)) for s,c in tot.items()})
for e in cf: pass
for p,i in pl.items():
    s=i['spec'].split('-')[-1]
    if s=='Restoration': continue
    seq=[(round((e['timestamp']-t0)/1000,1),ab.get(e.get('abilityGameID')),e.get('abilityGameID'),'Spirit' if e.get('targetID') in S else 'Effigy' if e.get('targetID') in Ef else act.get(e.get('targetID'),{}).get('name') if e.get('targetID') in act and e.get('targetID') not in pl else '') for e in cf if e['type']=='cast' and e.get('sourceID')==p and -4<=(e['timestamp']-t0)/1000<34]
    print('SEQ',s,' | '.join('%.0f %s%s'%(t,n,'>'+x if x else '') for t,n,_,x in seq if n not in('Melee',)))
json.dump({k:ab.get(k) for e in cf for k in[e.get('abilityGameID')]},open('names.json','w'))
