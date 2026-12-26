"""unpressed.py FILE.sqlite...: personal defensive orders of members but the tank that ended without a press, by spell and reason, and those whose bearer died within 3 s of the order."""
import sqlite3,json,sys,collections as C
T=C.Counter(); X=[]; F=0
for f in sys.argv[1:]:
    c=sqlite3.connect(f); ro=dict(c.execute('select guid,role from keystone_member')); nm=dict(c.execute('select guid,name from keystone_member')); kill=C.defaultdict(list)
    for g,t in c.execute('select guid,t from damage_taken where killed>0'): kill[g].append(t)
    O=C.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where type='order' and payload like '%\"kind\":\"defensive\"%' order by t"):
        if ro.get(g)=='tank' or g not in ro: continue
        j=json.loads(p); O[g,j['order_id']].append((t,j))
    for (g,o),v in O.items():
        st=[x[1]['state'] for x in v]; j=v[-1][1]
        if j['reason']=='own': continue
        how='fired' if 'fired' in st else j['state']+' '+j['reason']; T[j['spell_name'],how]+=1
        d=[t-v[0][0] for t in kill[g] if 0<=t-v[0][0]<=3000]
        if d and how!='fired': X.append((f[:3],nm[g],j['spell_name'],'>'.join(st),how,'dead +%.1f'%(d[0]/1000),{k:v[0][1].get(k) for k in('driver_spell','land_in_ms','fire_in_ms','projected_pct')}))
for k,v in sorted(T.items(),key=lambda x:(x[0][0],-x[1])): print(k,v)
for x in X: print(*x)
