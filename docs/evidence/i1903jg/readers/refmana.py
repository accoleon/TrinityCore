"""refmana.py: the reference Restoration shaman's mana in percent, the last reading before each second given and the lowest between"""
import sys
from refmat import *
r=ref('26582959'); pl=r.players(); g=[k for k,i in pl.items() if 'Resto' in i['spec']][0]; M=[]
for a in range(0,1640,200):
    try: ev=r.events('Casts','Friendlies',a,min(1638,a+200),check=False)
    except Exception as x: print(x); continue
    for e in ev:
        if e.get('sourceID')!=g or not e.get('classResources'): continue
        for c in e['classResources']:
            if c.get('type')==0 and c.get('max'): M.append((r.fs(e['timestamp']),round(100*c['amount']/c['max'])))
M.sort(); print(len(M),'readings')
for name,t in (('route pull 1',21),('10',115),('13',235),('Hoardmonger',270),('16',520),('17',574),('18-20',650),('fight at 700',700),('740',740),('21',788),('22',896),('Sentinel',919),('after him',1143),('Nalorakk block',1200),('1300',1300),('1400',1400)):
    v=[m for x,m in M if x<=t][-1:]; w=[m for x,m in M if t<=x<=t+60]; print(name,t,'s mana before',v,'lowest in the next 60 s',min(w) if w else None)
