"""refstream.py: the reference 26582959 as WORK/pk/ref.pkl: done [(s, member, creature, entry, amount)], first and last contact and death of each creature, casts."""
import pickle
from refmat import *
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ix/work'
M = {'Brewmaster':'Brew','Restoration':'Resto','Feral':'Feral','Arms':'Arms','Outlaw':'Outlaw'}
r=ref('26582959'); act,ab=r.master(); pl=r.players(); own=r.owner(); END=1646; gid=lambda a: act.get(a,{}).get('gameID')
spec={g:M[i['spec'].split('-')[-1]] for g,i in pl.items()}; done=[]; taken=[]; dead={}
for e in mpc.ref_damage_events(r,0,END):
    g=e.get('sourceID'); g=g if g in pl else own.get(g)
    if e['type']=='damage' and g in pl and e.get('targetID') not in pl and e.get('targetID') not in own and act.get(e.get('targetID'),{}).get('type')!='Player':
        done.append((r.fs(e['timestamp']),spec[g],(e['targetID'],e.get('targetInstance') or 0),gid(e['targetID']),e.get('amount',0)+e.get('absorbed',0)))
done.sort(key=lambda x:x[0])
for e in r.events('DamageTaken','Friendlies',0,END):
    if e['type']=='damage' and e.get('targetID') in pl: taken.append((r.fs(e['timestamp']),spec[e['targetID']],(e.get('sourceID'),e.get('sourceInstance') or 0),gid(e.get('sourceID')),e.get('amount',0)))
for e in r.events('Deaths','Enemies',0,END):
    if e['type']=='death': dead.setdefault((e['targetID'],e.get('targetInstance') or 0),[]).append(r.fs(e['timestamp']))
casts=[(r.fs(e['timestamp']),spec[e['sourceID']],e['abilityGameID']) for e in r.events('Casts','Friendlies',0,END) if e['type']=='cast' and e.get('sourceID') in pl]
pickle.dump(dict(done=done,taken=taken,dead=dead,casts=casts,name={v.get('gameID'):v.get('name') for v in act.values()},enemies=r.record['enemies'],forces=r.record['total_enemy_forces']),open(W+'/pk/ref.pkl','wb'))
