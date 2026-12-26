import sys,sqlite3,json
from ab import ours
from spdmgn import SPN
for path in sys.argv[1].split(','):
    for d,rn,k,i,st,lv,rt,mem in ours(f'/tmp/i1903sd-work/db/{path}.sqlite'):
        q=d.execute("select substr(u.guid,-2),(c.begin_ms-?)/1000.0,coalesce(c.end_ms-?,0)/1000.0,end_by,begin_x,begin_y,u.id from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=245855 order by 2",(st,st,rn,i)).fetchall()
        e5=[x for x in q if x[0]=='E5']; bb=[x for x in q if x[0]=='BB']
        dead=[(round((t-st)/1000),SPN.get(mem[g][0])) for t,g in d.execute("select t,guid from damage_taken where run_id=? and instance_id=? and killed=1",(rn,i)) if g in mem and e5 and e5[0][1]-30<(t-st)/1000<max(x[2] for x in e5)+30]
        why=''
        for x in bb[:2]:
            r=d.execute("select guid,spell,type,json_extract(payload,'$.caster_yd'),json_extract(payload,'$.spell') from event_row where 0").fetchone() if 0 else None
            f=d.execute("select t,guid,spell,amount from damage_done where target=? and t>=? order by t limit 1",(x[6],st+x[1]*1000-400)).fetchone()
            w=d.execute("select type,(select name from bot where bot.guid=event_row.guid),payload from event_row where instance_id=? and run_id=? and feature='pull' and type in('area_hit','woke','add','engaged','sight') and t between ? and ? and payload like '%11000565%' order by t limit 3",(i,rn,st+x[1]*1000-900,st+x[1]*1000+900)).fetchall()
            why+=f" BB {x[1]:.0f}-{x[2]:.0f} {x[3]} at({x[4]:.0f},{x[5]:.0f}) first dmg {(f[0]-st)/1000-x[1]:.1f}s {SPN.get(mem.get(f[1],(0,))[0])} {f[2]}" if f else f" BB {x[1]:.0f}-{x[2]:.0f} {x[3]} at({x[4]:.0f},{x[5]:.0f}) no dmg"
            why+=' '+' ; '.join(f"{a}:{json.loads(c).get('role') or ''}{json.loads(c).get('spell') or ''} {json.loads(c).get('why') or json.loads(c).get('reason') or ''} vic {json.loads(c).get('victim') or ''}" for a,b,c in w)
        print(path,k,rt,lv,'E5',[(round(x[1]),round(x[2])) for x in e5][:2],'|',why,'| dead',dead)
