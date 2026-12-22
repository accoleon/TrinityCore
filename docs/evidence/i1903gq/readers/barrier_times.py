"""the logs: when each of the five barriers goes on after the use, and distance; from applybuff where the Buffs pages cover, else none."""
import pickle
for k in (25,24,23,22,21):
    d=pickle.load(open(f'/tmp/gq/ref-{k}.pkl','rb')); u=[t for t,_,a in d['casts'] if a==1291894]
    ap=[e for e in d['buffs'] if e['abilityGameID']==1307578]
    for t in u:
        x=[(round(e['t']-t,2),d['players'][e['targetID']]['spec'].split('-')[1][:6],(e.get('absorb') or 0)//1000,e['type'][:7]) for e in ap if t-.3<e['t']<t+4 and e['type']!='removebuff']
        if x: print(k,round(t),x)
