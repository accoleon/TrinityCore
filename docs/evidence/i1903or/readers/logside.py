# the logged paladin of each run with one, seconds 40 to 90: healing with its absorbs, on the tank, casts a minute (mplus-compare environment)
from lib import *
import collections as C
from logrows import SP
for i in pal():
    r=mc.resolve_ref(i,cache); pl=r.players(); hp=next(g for g,p in pl.items() if p['spec']=='Paladin-Holy'); tk=next(g for g,p in pl.items() if p['role']=='tank'); A=C.Counter(); K=C.Counter()
    for e in r.events('Healing','Friendlies',check=False):
        if 40<=r.fs(e['timestamp'])<90 and e.get('sourceID')==hp and e.get('targetID') in pl: A['tank' if e['targetID']==tk else 'other',e['type']]+=e.get('amount',0)
    for e in r.events('Casts','Friendlies',check=False):
        if e['type']=='cast' and e.get('sourceID')==hp and 40<=r.fs(e['timestamp'])<90 and e['abilityGameID'] in SP: K[SP[e['abilityGameID']]]+=1.2
    print(i,'k/s',{k:round(v/5e4) for k,v in A.items() if v},'all',round(sum(A.values())/5e4),'casts/min',{k:round(v,1) for k,v in K.most_common()})
