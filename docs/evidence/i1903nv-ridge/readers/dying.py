# each death after The Hoardmonger's: last 10 s of hits, heals, health, position to the tank, auras begun, open orders. usage: dying.py DB RUN [FROM_PLACE]
import sys,json,sqlite3,collections as C
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    b=x['b']; tank=d.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=? and role='tank'",(run,inst)).fetchone()[0]
    for t,g in d.execute("select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t>? order by t",(run,inst,st+b[0]*1000)).fetchall():
        s=(t-st)/1000; pl='valley' if not b[2] or s<b[2] else 'snow' if not b[3] or s<b[3] else 'ridge'
        n,cl=d.execute("select name,class from bot where guid=?",(g,)).fetchone()
        h=C.defaultdict(lambda:[0,0,0])
        for sp,en,am,ab in d.execute("select t.spell,u.name,t.health_removed,t.absorbed from damage_taken t left join unit u on u.id=t.source where run_id=? and t.guid=? and t.t between ? and ?",(run,g,t-10000,t)):
            z=h[(sp,en)]; z[0]+=1; z[1]+=am or 0; z[2]+=ab or 0
        mh=d.execute("select max_hp from damage_taken where run_id=? and guid=? and t=?",(run,g,t)).fetchone()[0] or 1
        he=d.execute("select sum(h.effective) from heal_done h join unit u on u.id=h.target where run_id=? and h.t between ? and ? and u.low=? and u.guid like 'Player%'",(run,t-10000,t,g)).fetchone()[0] or 0
        hp=d.execute("select (t-?)/1000.0,hp*100/max_hp,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t",(t,run,g,t-10000,t)).fetchall()
        tk=d.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,tank,t)).fetchone()
        me=hp[-1] if hp else (0,0,0,0)
        fight=C.Counter(v[2] for v in {(v[3],v[2]):v for v in x['ev'] if s-10<v[0]<s}.values()) if x['ev'] else {}
        nm={e:q for e,q in d.execute("select distinct entry,name from unit")}
        print(f"## {route} {inst} {s:.1f} {pl} {n} class {cl} tank={g==tank} maxhp {mh//1000}k healed {100*he/mh:.0f}% from tank {((tk[0]-me[2])**2+(tk[1]-me[3])**2)**.5/100:.0f} yd")
        print('   hits',', '.join(f"{k[0]} {k[1]} x{v[0]} {100*v[1]/mh:.0f}%+{100*v[2]/mh:.0f}%abs" for k,v in sorted(h.items(),key=lambda z:-z[1][1])[:6]))
        print('   hp',' '.join(f"{a:.0f}:{q}" for a,q,_,_ in hp[::3]),'| struck',{nm.get(e,e):c for e,c in fight.items()})
