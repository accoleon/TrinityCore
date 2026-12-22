# bop.py: ticks of the bleed after Blessing of Protection, Divine Shield or Cloak of Shadows went on its bearer, in the seven logs
from fd import *
Z=1238439
for r,_ in load('logs',24):
    heal,cast=r['fr']; D=pickle.load(open(f"{sys.path[0]}/{r['name']}_fr.pkl",'rb')); s0=D['s0']
    for e in D['CastsF']:
        if e['type']!='cast' or e['abilityGameID'] not in(1022,642,31224): continue
        t=(e['timestamp']-s0)/1e3; p=e.get('targetID') if e['abilityGameID']==1022 else e['sourceID']
        tk=[round(x[0]-t,1) for x in r['T'] if x[1]==p and x[4]==Z and -11<x[0]-t<11]
        if tk: print(r['name'],'spell',e['abilityGameID'],'at %.0f s, ticks relative to it'%t,tk,'lost',[x[5]//1000 for x in r['T'] if x[1]==p and x[4]==Z and -11<x[0]-t<11])
