# path.py RUN A B step : logged members' places (game x,y), from events of resourceActor of the player
import sys,collections as C
from lg import load
o=load(int(sys.argv[1])); A,B,S=map(float,sys.argv[2:5]); P=C.defaultdict(dict)
for k in ('Casts','Friendlies'),('DamageDone','Friendlies'),('Healing','Friendlies'),('DamageTaken','Friendlies'),('DamageDone','Enemies'):
    for e in o['ev'][k]:
        if 'x' not in e or not A<=e['s']<B: continue
        i=e['sourceID'] if e.get('resourceActor')==1 else e['targetID']
        if i in o['pl']: P[int((e['s']-A)//S)].setdefault(i,(e['y']/100,-e['x']/100,round(100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1)))))
ids=sorted(o['pl'],key=lambda i:o['pl'][i]['role']!='tank')
print('      s ',' '.join('%-22s'%o['pl'][i]['spec'] for i in ids))
for b in sorted(P): print('%7.1f '%(A+b*S),' '.join('%-22s'%('(%.0f,%.0f) %d%%'%P[b][i] if i in P[b] else '-') for i in ids))
