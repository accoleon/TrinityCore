from split import *
import sqlite3
db=sqlite3.connect("/tmp/ng/nk.sqlite"); O=pickle.load(open("/tmp/ng/nk.pk","rb"))
print('parsed',[(o['label'],stack0(o['hits'])) for o in O])
C=[c[1] for c in db.execute("pragma table_info(keystone_run)")]
for r in db.execute("select id,party,route,started_ms,ended_ms,result,elapsed_ms,deaths,forces,run_ended_by,instance_id from keystone_run"): print(r)
print('wipes'); 
for r in db.execute("select t,guid,instance_id,substr(payload,1,300) from event_row where feature='wipe'"): print(r)
print('window')
for r in db.execute("select instance_id,t,type,by,substr(payload,1,330) from event_row where feature='controller' and type='burst_window' order by t limit 60"):
    s=[o for o in O if o['inst']==r[0]]
    if s and 'Shaman-Enhancement' in s[0]['members'].values(): print(s[0]['label'],round((r[1]-s[0]['start'])/1000,1),r[4])
for o in O:
    m=[x for x,s in o['members'].items() if s=='Shaman-Enhancement']
    if m: print(o['label'],[(round(c[0],1),c[2]) for c in o['casts'] if c[1]==m[0] and (c[2] in(114051,384352) or nm(c[2]) in('Ascendance','Doom Winds'))][:6])
