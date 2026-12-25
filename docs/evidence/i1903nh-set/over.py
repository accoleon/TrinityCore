"""What the projection of each gather begun onto 8 or more living creatures expects, beside what the seconds to the first death show."""
import sqlite3,json,math,collections,re
import importlib.util
src=open('/tmp/nh/ttd.py').read().split("TAU=")[0]; exec(src)
raw={}
for m in re.finditer(r"^\((\d+), (\d+), '[^']*', ([\d.]+), ([\d.]+),",open(TREE+'sql/updates/characters/bots/bots_2_data_bot_gather.sql').read(),re.M):
    e,k,t,o=int(m[1]),int(m[2]),float(m[3]),float(m[4]); b=raw.get(e)
    if not b or abs(k-20)<abs(b[0]-20): raw[e]=(k,t*1.1**(20-k),o*1.1**(20-k))
for f,run in (('/tmp/nh/ne.sqlite',2),('/tmp/nh/nd.sqlite',3)):
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:e for i,e in c.execute('select id,entry from unit')}
    for kid,inst,st,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(run,)).fetchall():
        M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(kid,))}; tk=[g for g in M if M[g]=='tank'][0]; hl=[g for g in M if 'heal' in M[g]][0]
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and payload like '%decide%' order by t",(run,inst)).fetchall():
            d=json.loads(p)
            if d['beside']<8 or t-st>260000: continue
            dead=[x for x, in c.execute("select t from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t>? order by t limit 1",(run,inst,t))]
            end=min((dead or [t+90000])[0],t+90000); pos=collections.defaultdict(dict)
            for ts,g,x,y,hp,mx in c.execute('select t,guid,x,y,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,inst,t,end)): pos[g][ts//1000]=(x/100,y/100,hp/mx)
            sec=sorted(set(pos[tk])&set(pos[hl])); far=[math.dist(pos[tk][s][:2],pos[hl][s][:2]) for s in sec]
            n=max(1,(end-t)/1000)
            taken=dict(c.execute('select guid,sum(health_removed) from damage_taken where run_id=? and instance_id=? and t between ? and ? group by guid',(run,inst,t,end)))
            comb=[(U[u],b,e or 1e18) for u,b,e in c.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=?',(run,inst))]
            mt=mo=0
            for s in range(int(n)):
                for e,b,en in comb:
                    if b<=t+s*1000<en and e in raw: mt+=raw[e][1]; mo+=raw[e][2]
            heal=c.execute('select sum(effective) from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ?',(run,inst,hl,t,end)).fetchone()[0] or 0
            oth=sum(v for g,v in taken.items() if g!=tk)
            low=sum(1 for g in pos for s in pos[g] if pos[g][s][2]<.5)/max(1,len(sec)); 
            print(f"{f[-9:-7]} {rt[4:]} {(t-st)/1000:4.0f} chance {d['proj_death_chance']:.2f} first death +{(dead[0]-t)/1000 if dead and dead[0]-t<130000 else -1:4.0f} | tank-healer >40yd {100*sum(x>40 for x in far)/max(1,len(far)):3.0f}% | tank loss k/s {taken.get(tk,0)/n/1e3:4.0f} model {mt*d['tank_reach']/n/1e3:4.0f} | others {oth/n/1e3:4.0f} model {mo*d['other_reach']/n/1e3:4.0f} | healer {heal/n/1e3:4.0f} model cap {d['party_heal']/1e3:4.0f} | members under half {low:.2f}")
