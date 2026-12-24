# landed bolts by cause, from the orders and the unassigned lines, seconds 0-420, reflected ones left out
import sqlite3,json,sys
from collections import Counter
for db in sys.argv[1:]:
    q=sqlite3.connect(f'file:{db}?mode=ro',uri=True); C=Counter(); ex={}
    for i,s in q.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
        R=[(t,y,json.loads(p)) for t,y,p in q.execute("select t,type,payload from event_row where coalesce(instance_id,json_extract(payload,'$.instance_id'))=? and type in('enemy_cast','enemy_cast_begin','order','kick_unassigned','kick_left_to_reflect') and t<? order by t,id",(i,s+423000))]
        for t,y,p in R:
            if y!='enemy_cast' or p['spell']!=1241214 or t>s+420000: continue
            b=[(a,x) for a,yy,x in R if yy=='enemy_cast_begin' and x['spell']==1241214 and x['caster_guid']==p['caster_guid'] and t-3000<a<t]
            if not b: continue
            a0,x=b[-1]; c=x['cast_id']
            if any(yy=='kick_left_to_reflect' and z['cast_id']==c for _,yy,z in R): C['left to Spell Reflection']+=1; continue
            o=[z for _,yy,z in R if yy=='order' and z.get('kind')=='kick' and z.get('cast_id')==c]
            u=[z['why'] for _,yy,z in R if yy=='kick_unassigned' and z['cast_id']==c]
            if o: k='an order that failed: '+o[-1]['state']+' '+o[-1]['reason']
            elif u:
                w=[v.split(':')[1].split('(')[0] for v in u[0].split(',')]
                k='two or more dead' if w.count('dead')>=2 else 'nobody free in reach' if not any(v in('conflict','cheaper_order') for v in w) and 'out_of_reach' in w else 'every interrupt on cooldown' if not any(v in('conflict','cheaper_order','out_of_reach') for v in w) else 'a member held for another cast (or away and held)'
            else: k='no line'
            C[k]+=1; ex.setdefault(k,[]).append(f'{i}@{(a0-s)/1000:.1f}')
    print(db,sum(C.values()))
    for k,v in C.most_common(): print('  ',v,k,' '.join(ex.get(k,[])))
