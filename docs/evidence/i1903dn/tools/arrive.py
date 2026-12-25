# Each melee dealer ordered to an Effigy: seconds from the order until it stands within 7 yd, or never and which rows its own movement wrote meanwhile.
import sqlite3,sys,json,math,statistics as st
from collections import Counter,defaultdict
RANGED={262,264,65,105}
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); ok=[];never=[];why=Counter()
    for kr,inst,s0 in Q("select id,instance_id,started_ms from keystone_run"):
        M=dict(Q("select guid,spec from keystone_member where keystone_run=?",kr)); s1=s0+int(sys.argv[1])*1000
        U={lo:x for x,lo in Q("select id,low from unit where entry=245567")}
        O=defaultdict(dict)
        for g in M:
            if M[g] in RANGED: continue
            for t,p in Q("select t,payload from event_row where type='order' and guid=? and t between ? and ? and payload like '%\"target_entry\":245567%'",g,s0,s1):
                d=json.loads(p); o=O[g,d['order_id']]; o.setdefault('a',t) if d['state']=='issued' else None; o['low']=d['target_guid']
                if d['state'] not in('issued','accepted','fired'): o['b']=t
        for (g,_),o in O.items():
            if 'a' not in o or o['low'] not in U: continue
            b=o.get('b',s1); e=Q("select x,y from creature_sample where instance_id=? and unit=? limit 1",inst,U[o['low']])
            if not e: continue
            P=[(t,math.hypot(x-e[0][0],y-e[0][1])/100) for t,x,y in Q("select t,x,y from member_sample where guid=? and t between ? and ? order by t",g,o['a'],b)]
            hit=next((t for t,d in P if d<=7),None)
            if hit: ok.append((hit-o['a'])/1000)
            elif b-o['a']>=3000:
                never.append((b-o['a'])/1000)
                C=Counter((ty,json.loads(p).get('why') or json.loads(p).get('what') or json.loads(p).get('reason') or json.loads(p).get('gate')) for ty,p in Q("select type,payload from event_row where guid=? and t between ? and ? and type not in('order','cast','used','window')and feature in('melee_gate','target','avoid','hazard','step','walk','stand','move') ",g,o['a'],b))
                why.update(k for k in C)
                print(f"  i{inst} {M[g]} {(o['a']-s0)/1000:.0f}s ordered {(b-o['a'])/1000:.0f} s, nearest {min([d for _,d in P] or [0]):.0f} yd",dict(C.most_common(5)))
    print(db,"arrived",len(ok),"after s median",round(st.median(ok),1),"over 3 s",sum(x>3 for x in ok),"never",len(never),why.most_common(8))
