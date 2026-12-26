import sqlite3,json,sys,statistics as S,collections as C
"""shield.py FILE...: Divine Shield and Cloak of Shadows orders: how long before the hit they were issued and pressed, and how often the global cooldown held them."""
for f in sys.argv[1:]:
    c=sqlite3.connect(f)
    for sp in(642,31224):
        a=[];b=[];h=C.Counter()
        O={}
        for g,p in c.execute("select guid,payload from event_row where type='order' and payload like '%\"kind\":\"defensive\"%' and payload like ? ",(f'%"spell":{sp},%',)):
            j=json.loads(p)
            if j['reason']=='own': continue
            if j['state']=='issued': a.append(j['land_in_ms']); O[g,j['order_id']]=j['fire_in_ms']
            if j['state']=='fired': b.append(j['land_in_ms'])
        for p, in c.execute("select payload from event_row where type='defensive_order' and payload like ?",(f'%"spell":{sp},%',)):
            j=json.loads(p); 
            if j.get('what')=='held': h[j['why']]+=1
        print(f,sp,'issued ms before',sorted(a),'fire in',sorted(O.values()),'pressed ms before',sorted(b),dict(h))
