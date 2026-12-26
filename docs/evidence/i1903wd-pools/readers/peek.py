import pickle,sys,collections
d=pickle.load(open(f'logs/{sys.argv[1]}.pkl','rb')); b0,b1=d['boss']; pl=d['players']; print(pl)
print({k:(len(v),v[:2]) for k,v in d['pos'].items() if k.split('.')[0] in map(str,pl)})
n=lambda a:d['actors'].get(a,('?',))[0]
for e in d['EnemyCasts']:
    if e['t']>b0-60: print(round(e['t'],2),e['type'],n(e['sourceID']),e.get('sourceInstance'),d['ab'].get(e['abilityGameID']),e['abilityGameID'])
for e in d['DamageTaken']:
    if e.get('abilityGameID') in(1235125,1234681): print(round(e['t'],2),n(e['targetID']),e['abilityGameID'],e.get('tick'),{k:v for k,v in e.items() if k in('x','y','hitPoints','amount','maxHitPoints')})
