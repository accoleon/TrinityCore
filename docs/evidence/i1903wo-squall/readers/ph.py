"""ph.py ARCHIVE PARTY FROM TO SPEC,...: the members' places, creatures that joined, and every event row of the members between two seconds."""
import sys
from common import *
lab,a,b,w=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]),sys.argv[5].split(',')
k=[i for i,v in KEYS.items() if v[0]==lab][0]; _,run,inst,s,*_=KEYS[k]
for g in guids(k):
    v=c.execute("select t,x/100.,y/100. from member_sample where guid=? and t between ? and ? order by t",(g,s+a*1000,s+b*1000)).fetchall()
    print(who(g),' '.join(f'{sec(k,t):.1f}:({x:.0f},{y:.0f})' for t,x,y in v[::2]))
u=c.execute("select f.unit,f.begin_ms,f.begin_x,f.begin_y,f.end_ms,f.end_by from creature_combat f join unit u on u.id=f.unit where f.run_id=? and f.instance_id=? and begin_ms between ? and ?",(run,inst,s+a*1000,s+(b+20)*1000)).fetchall()
for r in u: print('combat',c.execute('select name,entry from unit where id=?',(r[0],)).fetchone(),round(sec(k,r[1]),1),*map(round,r[2:4]),r[4] and round(sec(k,r[4]),1),r[5])
ids=','.join(str(g) for g in guids(k) if who(g) in w)
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({ids}) order by t",(run,s+a*1000,s+b*1000)):
    if f in('rotation','cooldown','facing','consumable','spacing','heal','timeline'): continue
    if ty in('burn_ahead','defensive_forecast','burst_window','guard_window','external_wait','defensive_hold'): continue
    print(round(sec(k,t),2),who(g),f,ty,p[:460])
