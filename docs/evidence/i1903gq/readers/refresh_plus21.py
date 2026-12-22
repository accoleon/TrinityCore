import pickle
d=pickle.load(open('/tmp/gq/ref-21.pkl','rb'))
for e in d['buffs']:
    if e['abilityGameID']==1307578 and 900<e['t']<940: print(round(e['t'],2),e['type'],d['players'][e['targetID']]['spec'],e.get('absorb'))
print([(round(e['t'],2),e['amount'],d['players'][e['targetID']]['spec']) for e in d['abs'] if e['abilityGameID']==1307578 and 905<e['t']<940 and 'Subt' in d['players'][e['targetID']]['spec']])
print([(round(e['t'],1),d['players'][e['targetID']]['spec']) for e in d['taken'] if e.get('overkill') and 780<e['t']<930])
