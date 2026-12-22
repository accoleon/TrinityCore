"""The logs: direct hits on the vessel's caster in the 2 s of its channel, and the barriers of that use."""
import pickle
for k in (25,24,23,22,21):
    d=pickle.load(open(f'/tmp/gq/ref-{k}.pkl','rb')); N=d['names']
    U=[(t,s) for t,s,a in d['casts'] if a==1291894]
    for t,s in U:
        b=[round(e['t']-t,1) for e in d['buffs'] if e['abilityGameID']==1307578 and e['type']!='removebuff' and t<=e['t']<=t+4.5]
        h=[(round(e['t']-t,2),N.get(e['abilityGameID'],e['abilityGameID']),e['amount']) for e in d['taken'] if e['targetID']==s and t<=e['t']<t+2 and not e.get('tick') and e['amount']]
        n=[round(x-t,2) for x,q,a in d['casts'] if q==s and t<x and a!=1291894][:1]
        print('+%d'%k,round(t),'barriers',b or 'page not cached','| next cast at',n,'| direct hits',h)
