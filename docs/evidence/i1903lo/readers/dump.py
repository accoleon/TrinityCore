"""which hits a Slayer's Strike follows at once: the log's whole run against ours; a use counts once however many it strikes"""
exec(open('ref20.py').read().split("A=float")[0])
import sqlite3
NM={12294:'Mortal Strike',260798:'Execute',1269383:'Heroic Strike',1464:'Slam',7384:'Overpower',845:'Cleave',50622:'Bladestorm strike',446005:'Reap the Storm',167105:'Colossus Smash',1:'swing',315961:'Dreadnaught',202168:'Impending Victory'}

ev=set()
for a,b in((0,205),(208,395),(505,730),(740,930),(910,1145),(1301,1398)):
    ev|={(r.fs(e['timestamp']),e['abilityGameID'],e['targetID'],e.get('targetInstance') or 0) for e in r.events('DamageDone','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='damage'}
ev=sorted(ev); import pickle; pickle.dump(ev,open('refdmg.pkl','wb'))
cs=set()
for a,b in((0,205),(208,395),(505,730),(740,930),(910,1145),(1301,1398)):
    cs|={(r.fs(e['timestamp']),e['abilityGameID'],e.get('targetID'),e.get('targetInstance') or 0) for e in r.events('Casts','Friendlies',a,b) if e.get('sourceID')==4 and e['type']=='cast'}
pickle.dump(sorted(cs),open('refcast.pkl','wb'))
