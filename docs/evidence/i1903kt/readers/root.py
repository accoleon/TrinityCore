import sqlite3,json,sys
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903kt/logs/worldserver/bots-events.sqlite?mode=ro',uri=True); t0=int(open('/home/accoleon/wowmidnight-runtime/tmp-kt/tR').read()); n=dict(c.execute("select guid,name from bot"))
for t,g,f,y,p in c.execute("select t,guid,feature,type,payload from event where t>? order by t",(t0,)):
    if n.get(g,'')[:-1] not in('Kedrelsor','Braevlitoth','Gelvein'): continue
    d=json.loads(p)
    if y=='enemycast' or d.get('spell') in(1044,212552,1240280,1241464) and y not in('step',) : print(round((t-t0)/1000,2),n[g],f,y,{k:d[k] for k in('entry','spell','target','aura','damage','result','what','impact_ms','spell_name') if k in d})
