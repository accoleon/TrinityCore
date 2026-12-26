"""sqsum.py ARCHIVE PARTY SECOND: the scripted spots of the Raging Squall before SECOND, its tornadoes, the members' places each half second."""
import sys,re
from common import *
lab,ts=sys.argv[2],float(sys.argv[3])
k=[i for i,v in KEYS.items() if v[0]==lab][0]; _,run,inst,s,*_=KEYS[k]; T=s+ts*1000
for t,p in c.execute("select t,payload from event_row where feature='avoid' and type='hazard' and t between ? and ? and payload like '%spot_snapshot%'",(T-4500,T+500)):
    p=json.loads(p)
    if p['instance']==inst: print('stored',round(sec(k,t),2),p['trigger_spell_id'],p['players'])
seen={}
for t,u,x,y in c.execute("select t,unit,x/100.,y/100. from creature_sample s join unit u on u.id=s.unit where u.entry=244696 and s.run_id=? and s.instance_id=? and t between ? and ? order by t",(run,inst,T-100,T+2500)):
    if u not in seen: seen[u]=1; print('tornado',u,round(sec(k,t),2),round(x,1),round(y,1))
for g in guids(k):
    v=c.execute("select t,x/100.,y/100. from member_sample where guid=? and t between ? and ? order by t",(g,T-3800,T+300)).fetchall()
    print(who(g),' '.join(f'{sec(k,t):.1f}:({x:.1f},{y:.1f})' for t,x,y in v))
for r in c.execute(f"select t,guid,x/100.,y/100.,z/100.,health_removed,source from damage_taken where spell=1235635 and t between ? and ? and guid in({','.join(map(str,guids(k)))})",(T-200,T+300)): print('hit',round(sec(k,r[0]),2),who(r[1]),*r[2:])
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where t between ? and ? and guid in({','.join(map(str,guids(k)))}) and feature in('avoid') order by t",(T-3400,T+200)): print(round(sec(k,t),2),who(g),ty,p[:420])
