from lib import *; import json,sys,math
p=sys.argv[1]
for route in ('blood','log-23320902','log-24460440','log-24953478'):
    for i,P in enumerate(ours(p,route)):
        h=[g for g,m in P.mem.items() if m[0] in (65,257,256,264,270,105)][0]
        for t,g,pl in P.d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ? order by t",(P.run,P.inst,P.st,P.st+622000)):
            d=json.loads(pl); pos=lambda q:P.d.execute("select x/100.,y/100.,hp from member_sample where guid=? and t<=? order by t desc limit 1",(q,t)).fetchone()
            a,b=pos(g),pos(h); yd=round(math.dist(a[:2],b[:2])) if a and b else None
            k=P.d.execute("select u.name,d.spell,sum(d.health_removed) s from damage_taken d left join unit u on u.id=d.source where d.guid=? and d.t between ? and ? group by 1,2 order by s desc limit 3",(g,t-6000,t)).fetchall()
            r={a_:b_ for a_,b_ in d.items() if any(w in a_ for w in('ready','defens','extern')) and b_ not in ('',[],None)}
            print(f'{route} key {i} {(t-P.st)/1000:.0f} s {P.mem[g][1]} ({SP.get(P.mem[g][0])}) killer {d.get("killer_name")}; healer {yd} yd'+(' (dead)' if b and not b[2] and g!=h else '')+'; last 6 s:',', '.join(f'{n} {s} {x/1e3:.0f}k' for n,s,x in k),'| ready:',str(r)[:420])
