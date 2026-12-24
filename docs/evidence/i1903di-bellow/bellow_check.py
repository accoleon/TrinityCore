# bellow_check.py DB: The Hoardmonger's fights: the end of each, every bellow per member (strike, ticks, health before, lowest in the 8 s after,
# what stood on it or was cast by it), deaths within 8 s of a bellow, near-death releases with the health at them and the lowest after,
# planned guard uses in his fights only. Healths are percent of the maximum.
import sqlite3,sys,json,collections as C
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
SP={71:"Arms",262:"Ele",261:"Sub",250:"Blood",65:"Holy",268:"Brew",264:"Resto",103:"Feral",260:"Outl",104:"Guard",577:"Havoc",70:"Ret",251:"Frost"}
HEAL={'Resto','Holy'}
NAMED={108271:'Astral Shift',108280:'Healing Tide',98008:'Spirit Link',498:'Divine Protection',642:'Divine Shield',31821:'Aura Mastery',633:'Lay on Hands',
 6940:'Sacrifice',1022:'Blessing of Protection',403876:'Divine Protection',118038:'Die by the Sword',97462:'Rallying Cry',61336:'Survival Instincts',22812:'Barkskin',
 48792:'Icebound',55233:'Vampiric',115203:'Fortifying Brew',5277:'Evasion',31224:'Cloak',198589:'Blur',1307578:'Soulcoil Barrier',1295247:'health potion',6262:'healthstone'}
def low(g,a,b):
    return db.execute("select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and max_hp>0",(R,g,a,b)).fetchone()[0]
def rnd(x): return None if x is None else round(x)
ends=C.Counter(); dead=[]; bellows=0; beats=C.defaultdict(list); fights=[]
for n,(kid,i,route,s0) in enumerate(db.execute("select id,instance_id,route,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    mem={g:SP.get(s,s) for g,s in db.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
    fs=db.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name like '%Hoard%' order by opened_ms",(R,i)).fetchall()
    if not fs: print('== key',n,route,'never opened him'); ends['not reached']+=1
    for t0,t1,res in fs:
        last=t1 or db.execute("select max(t) from member_sample where run_id=? and instance_id=?",(R,i)).fetchone()[0]
        fights.append((i,t0,last)); ends[res or 'cut']+=1
        print('== key',n,route,'opened at',round((t0-s0)/1000),'s',res or 'cut','after',round((last-t0)/1000),'s')
        hits=db.execute("select t,guid,spell,health_removed+absorbed,max_hp,killed from damage_taken where run_id=? and instance_id=? and spell in(1235125,1234681) and t between ? and ? order by t",(R,i,t0,last+2000)).fetchall()
        ws=[]
        for h in hits:
            if not ws or h[0]-ws[-1]>20000: ws.append(h[0])
        for w in ws:
            bellows+=1
            for g,sp in sorted(mem.items(),key=lambda x:x[1] not in HEAL):
                mine=[h for h in hits if h[1]==g and w-50<=h[0]<w+9500]
                if not mine: continue
                pct=[round(100*h[3]/h[4]) if h[4] else 0 for h in mine]
                pre=db.execute("select 100.0*hp/max_hp from member_sample where run_id=? and guid=? and t<? order by t desc limit 1",(R,g,mine[0][0])).fetchone()
                lo=low(g,w,w+8000)
                d=db.execute("select min(t) from event_row where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?",(R,g,w,w+8000)).fetchone()[0]
                used=[(round((t-w)/1000,1),NAMED[s]) for t,s in db.execute("select t,json_extract(payload,'$.spell') from event_row where run_id=? and guid=? and type in('cast','defensive_order','external_order','guard_spent') and t between ? and ?",(R,g,w-12000,w+8000)).fetchall() if s in NAMED]
                if d: dead.append((n,round((w-t0)/1000),sp,round((d-w)/1000,1)))
                beats[sp in HEAL].append((round((w-t0)/1000),lo or 0,pct[0]))
                print(f"  {(w-t0)/1000:6.1f} {sp:5} before {rnd(pre[0]) if pre else None} strike {pct[0]} ticks {pct[1:]} lowest {rnd(lo)}{' DIED +%.1f'%((d-w)/1000) if d else ''} {sorted(set(used))}")
print('== fights',dict(ends),'bellows',bellows,'deaths within 8 s of one',len(dead),dead)
for h in(True,False):
    for a,b in((0,160),(160,400)):
        x=sorted(l for t,l,s in beats[h] if a<=t<b)
        if x: print('healer' if h else 'others',f'{a}-{b} s: lowest health median {x[len(x)//2]:.0f} worst {x[0]:.0f} n {len(x)}')
sp=dict(db.execute("select guid,spec from keystone_member")); rel=[]
for t,g,i,p in db.execute("select t,guid,instance_id,payload from event_row where run_id=? and type='guard_spent' order by t",(R,)).fetchall():
    d=json.loads(p); lo=low(g,t,t+4000); f=next((a for j,a,b in fights if j==i and a<=t<=b),None)
    rel.append((SP.get(sp.get(g)),NAMED.get(d['spell'],d['spell']),round(d['hp_pct']),rnd(lo),round((t-f)/1000) if f else 'trash'))
print('== near-death releases',len(rel),'in his fights',sum(r[4]!='trash' for r in rel),'lowest in 4 s under 50 %:',sum((r[3] or 0)<50 for r in rel)); [print('  ',*r) for r in rel]
O={}
for t,i,p in db.execute("select t,instance_id,payload from event_row where run_id=? and feature='controller' and type='order' and json_extract(payload,'$.kind')='guard' order by id",(R,)):
    d=json.loads(p); O[(i,d.get('order_id',d.get('id')))]=(t,d)
c=C.Counter(); why=C.Counter()
for (i,_),(t,d) in O.items():
    if not any(j==i and a-5000<=t<=b for j,a,b in fights) or d['state'] in('issued','accepted'): continue
    k='on time' if d['state']=='fired' and abs(d['late_ms'])<=2000 else 'off time' if d['state']=='fired' else d['state']
    c[k]+=1
    if k!='on time': why[(k,d.get('reason'),d.get('held'),NAMED.get(d.get('spell'),d.get('spell')))]+=1
print('== planned guard uses in his fights',dict(c),'on time %.1f%%'%(100*c['on time']/max(1,sum(c.values()))),'(by the order\'s late_ms; guard_uses.py gives the whole key by the window\'s real start)')
for k,v in why.most_common(15): print('  ',v,*k)
