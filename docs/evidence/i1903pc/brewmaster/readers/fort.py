import sqlite3,json,collections as C
from aut import keys
import sys
for db in sys.argv[1:]:
    for d,inst,st,ru,g,M,k in keys(db):
        L=[]
        for t,y,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and payload like '%115203%' and type in('order','defensive_order','defensive','cast_verified','cast_unverified') and t between ? and ? order by t",(ru,g,st,st+130000)):
            j=json.loads(p)
            if y=='order' and j.get('state') not in('landed',): continue
            h=d.execute('select 100*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()[0]
            L.append((round((t-st)/1000,1),y,j.get('state'),j.get('reason'),j.get('driver_spell'),h))
        print(db,inst,'dead',k and (k-st)//1000,L)
