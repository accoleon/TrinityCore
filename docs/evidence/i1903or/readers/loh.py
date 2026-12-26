from lib import *
for i in pal():
    r=mc.resolve_ref(i,cache)
    for e in r.events('Healing','Friendlies',check=False):
        if e['abilityGameID'] in(633,471195) and e['type']=='heal': print(i,round(r.fs(e['timestamp'])),e['abilityGameID'],r.players()[e['targetID']]['spec'],'raw',e.get('amount',0)+e.get('overheal',0)+(e.get('absorbed') or 0),'eff',e['amount'],'target max',e.get('maxHitPoints'),'crit',e.get('hitType'))
