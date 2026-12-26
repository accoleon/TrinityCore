"""orders.py DB: accepted defensive orders by how they ended, on hits projected to kill: fired in time / late / after / expired"""
import sqlite3,sys,json,collections
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); O={}
for t,run,inst,g,p in c.execute("select t,run_id,instance_id,guid,payload from event_row where type='order' and payload like '%\"kind\":\"defensive\"%' order by t"):
    p=json.loads(p); O.setdefault((run,inst,p['order_id']),[]).append((t,p))
T=collections.Counter(); late=[]
for k,v in O.items():
    s={}
    for t,p in v: s.setdefault(p['state'],(t,p))
    if 'accepted' not in s: 
        T['not accepted '+v[-1][1]['state']+' '+v[-1][1]['reason']]+=1; continue
    a=s['accepted'][1]; kill=a['projected_pct']<=0
    if 'fired' in s:
        p=s['fired'][1]; L=p['fire_in_ms']; b='foreign' if p['spell']!=a['spell'] else ('intime' if L>-120 else 'late<500' if L>-500 else 'late<1000' if L>-1000 else 'late')
        T[('kill ' if kill else 'low ')+'fired '+b]+=1
        if L<=-500: late.append((k,a['spell_name'],L,p['land_in_ms'],a['fire_in_ms']))
    else: T[('kill ' if kill else 'low ')+v[-1][1]['state']+' '+v[-1][1]['reason']]+=1
    
for a,b in sorted(T.items()): print(a,b)
for x in late[:25]: print(x)
