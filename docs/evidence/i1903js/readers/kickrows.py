"""kickrows.py DB:RUN SUFFIX FROM TO: kick orders, open needs, unassigned casts and casts begun, second by second"""
import sys; from heart import *
P=party(sys.argv[2]); a,b=map(float,sys.argv[3:5])
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and (type like 'kick%' or type like 'interrupt%' or type like 'enemy_cast%' or (type='order' and payload like '%\"kind\":\"kick\"%')) order by t,id",(r,P['T']+a*1000,P['T']+b*1000)):
    d=json.loads(p)
    if g and g not in P['M'] and d.get('instance_id')!=P['inst']: continue
    if not g and d.get('instance_id',P['inst'])!=P['inst']: continue
    if ty=='order' and d.get('party') is not None and not str(d.get('bot','')).endswith(P['s']): continue
    if d.get('caster_entry')==245145: continue
    print(f"{(t-P['T'])/1000:6.2f} {ty} "+' '.join(f'{k}={v}' for k,v in d.items() if k in('order_id','bot','target_guid','caster_guid','spell','state','reason','cost','danger','end_in_ms','due_in_ms','age_ms','attempt','why','cast_id','remaining_ms','result','step_in','due_ms','predicted','lead_ms')))
