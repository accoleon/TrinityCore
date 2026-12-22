"""Reference: each taunt cast by the tank on an enemy, the enemy's swings before and after (retail: how long until its swings go to the taunter)."""
import sys; sys.path.insert(0,'/tmp/i1903en'); import refs,collections
T={115546:'Provoke',6795:'Growl',62124:'Hand of Reckoning',56222:'Dark Command'}
C=collections.Counter(); lat=[]; pre=[]
for i in ('26582959','27596246','27700909','24884139','26135323','27351116','22537757','22980036','27294038','26772604','27681167','25942770'):
    R=refs.get(i); tk=set(R.by_role('tank')); ac=R.master()[0]; M=collections.defaultdict(list)
    for e in R.events('DamageTaken',check=False):
        if e['type']=='damage' and e.get('abilityGameID')==1 and e.get('sourceID'): M[(e['sourceID'],e.get('sourceInstance',0))].append((R.fs(e['timestamp']),e['targetID']))
    for e in R.events('Casts',check=False):
        if e['type']=='cast' and e['abilityGameID'] in T and e['sourceID'] in tk and e.get('targetID'):
            t=R.fs(e['timestamp']); L=M.get((e['targetID'],e.get('targetInstance',0)),[]); b=[x for x in L if x[0]<=t]; a=[x for x in L if t<x[0]<=t+8]
            if a and b and b[-1][1]!=e['sourceID']:
                C['on another before; first swing after: '+('taunter' if a[0][1]==e['sourceID'] else 'other')]+=1; lat.append((round(a[0][0]-t,2),a[0][1]==e['sourceID']))
            elif not b: C['taunt before its first swing; first swing: '+('taunter' if a and a[0][1]==e['sourceID'] else 'other' if a else 'none')]+=1; pre.append((i,round(t),ac[e['targetID']]['name']))
            else: C['held already']+=1
print(C); print(sorted(lat)); print(pre)
