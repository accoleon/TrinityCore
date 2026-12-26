"""dead.py FILE.sqlite [--brief]: every death in a key (a killing blow, or a member sample at zero health no killing blow explains) with 6 s of health and hits,
distances, the last forecasts, own defensives held, what stood ready (externals, Forbearance); then every Purgatory use."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
K={i:(z,e,q,p) for q,i,z,e,p in c.execute('select id,instance_id,started_ms,ended_ms,party from keystone_run')}
mem={g:(i,sp,r,n) for i,g,sp,r,n in c.execute('select r.instance_id,m.guid,m.spec,m.role,m.name from keystone_member m join keystone_run r on r.id=m.keystone_run')}
nm={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety'}
EXT={633:'Lay on Hands',1022:'Blessing of Protection',6940:'Sacrifice'}
def at(g,t): return c.execute('select x,y,hp,max_hp from member_sample where guid=? and t<=? order by t desc limit 1',(g,t)).fetchone()
def unit(u):
    r=c.execute('select name,entry from unit where id=?',(u,)).fetchone() if u else None
    return f'{r[0]} {r[1]}' if r else 'none'
def forb(g,t):
    r=c.execute("select t,what,duration_ms from member_aura where guid=? and spell=25771 and t<=? order by t desc,id desc limit 1",(g,t)).fetchone()
    if r: return f'aura row {r[1]} {(t-r[0])/1000:.1f} s before'
    casts=c.execute("select t,payload from event_row where type in('cast','cast_verified','external_cast') and t between ? and ? and instance_id=?",(t-30000,t,mem[g][0])).fetchall()
    hit=[f"{json.loads(p).get('spell')} {(t-x)/1000:.0f}s before on {json.loads(p).get('target')}" for x,p in casts if json.loads(p).get('spell') in(633,642,1022)]
    return ('casts in 30 s: '+', '.join(sorted(set(hit)))) if hit else 'none (no 633/642/1022 cast in 30 s)'
rows=c.execute('select t,guid,instance_id,spell,source,overkill,x,y from damage_taken where killed=1 order by instance_id,t').fetchall()
rows=[r for r in rows if r[2] in K and r[0]>=K[r[2]][0] and r[0]<=K[r[2]][0]+2000000]
for g,(i,sp,r,n) in mem.items():
    z,e,_,_=K[i]; last=-1e9
    for t,in c.execute('select t from member_sample where guid=? and hp=0 and t between ? and ?',(g,z,e or z+2000000)):
        if t-last>30000 and not any(x[1]==g and abs(x[0]-t)<5000 for x in rows): rows.append((t,g,i,None,None,0,0,0)); print('ZERO HEALTH WITHOUT KILLING BLOW',n,(t-z)/1000)
        last=t
print(f'## {sys.argv[1]}: {len(rows)} deaths')
brief='--brief' in sys.argv
for t,g,i,sp,src,ok,_,_ in sorted(rows,key=lambda r:(r[2],r[0])):
    z,e,q,party=K[i]; s=mem[g]; p=at(g,t)
    D={}
    for o,(j,_,r,_) in mem.items():
        if j==i and r in('healer','tank') and o!=g:
            x=at(o,t); D[r]=(round(((p[0]-x[0])**2+(p[1]-x[1])**2)**.5/100,1),round(100*x[2]/x[3]))
    print(f"\nkey {i} run {q} {s[3]} s {(t-z)/1000:.1f} {nm.get(s[1])} by spell {sp} / {unit(src)} overkill {ok} | distance yd, health % {D}")
    if brief: continue
    print('  health', ' '.join(f"{(x-t)/1000:.1f}:{100*h/m:.0f}" for x,h,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? order by t',(g,t-6000,t)) if m))
    print('  hits', ' '.join(f"{(x-t)/1000:.1f}:{s_}:{unit(u).split()[0] if False else ''}{round(a or 0)}%>{round(h or 0)}" for x,s_,u,a,h in c.execute('select t,spell,source,100.0*(health_removed+absorbed+blocked)/max_hp,100.0*hp/max_hp from damage_taken where guid=? and t between ? and ? order by t',(g,t-6000,t)) if (a or 0)>3))
    print('  forecast', [f"{(x-t)/1000:.1f}s {j['ahead_3s_pct']:.0f}/{j['ahead_pct']:.0f}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='defensive_forecast' and guid=? and t between ? and ? order by t",(g,t-9000,t)))][-4:])
    print('  held', [f"{(x-t)/1000:.1f} {j['held']} {j['why']}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='defensive_hold' and guid=? and t between ? and ? order by t",(g,t-9000,t))) if j['held']][-4:])
    dh=c.execute("select t,payload from event_row where type='defensive_hit' and guid=? and t between ? and ? order by t desc limit 1",(g,t-6000,t+1500)).fetchone()
    if dh:
        j=json.loads(dh[1]); rd=j.get('ready',{})
        print(f"  defensive_hit {(dh[0]-t)/1000:.1f} none_why {j.get('none_why')!r} order {j.get('order_state')} {j.get('spell')} | own remaining ms {[(o[0],o[1]) for o in rd.get('own',[])]} | externals remaining ms {[(o[0],EXT.get(o[1],o[1]),o[2]) for o in rd.get('externals',[])]}")
    else: print('  no defensive_hit row within 6 s')
    print('  external waits', [f"{(x-t)/1000:.1f} {j.get('why')} {j.get('spell','')}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select t,payload from event_row where type='external_wait' and instance_id=? and t between ? and ? order by t",(i,t-6000,t)))][-5:])
    print('  healer casts', [f"{(x-t)/1000:.1f} {j.get('spell')}>{j.get('target')}" for x,j in ((x,json.loads(y)) for x,y in c.execute("select e.t,e.payload from event_row e join keystone_member m on m.guid=e.guid and m.role='healer' join keystone_run r on r.id=m.keystone_run and r.instance_id=? where e.type='cast_verified' and e.t between ? and ? order by e.t",(i,t-5000,t)))][-6:])
    print('  forbearance:',forb(g,t))
    print('  own casts', [f"{(x-t)/1000:.1f} {json.loads(y).get('spell')}" for x,y in c.execute("select t,payload from event_row where type='cast_verified' and guid=? and t between ? and ? order by t",(g,t-6000,t))][-8:])
print('\n## Purgatory uses (114556 absorbed on a hit)')
for t,g,i,sp,src,ab,hp,mx in c.execute("select t,guid,instance_id,spell,source,absorbs,hp,max_hp from damage_taken where absorbs like '%114556:%' order by instance_id,t"):
    if i not in K: continue
    ask=sum(int(a.split(':')[1]) for a in ab.split(',') if a.startswith('114556:'))
    hits=c.execute('select count(*),coalesce(sum(health_removed),0),coalesce(sum(absorbed),0) from damage_taken where guid=? and t>? and t<=?',(g,t,t+3000)).fetchone()
    heal=c.execute('select coalesce(sum(amount),0),coalesce(sum(effective),0),coalesce(sum(absorbed),0) from heal_done where target=? and t>? and t<=?',(g,t,t+3000)).fetchone() if False else None
    hs=[(x,round(100*h/m)) for x,h,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t>? and t<=? order by t',(g,t,t+4500)) if m]
    dead=any(h==0 for _,h in hs) or c.execute('select count(*) from damage_taken where guid=? and killed=1 and t between ? and ?',(g,t,t+4500)).fetchone()[0]>0
    print(f"key {i} {mem[g][3]} s {(t-K[i][0])/1000:.1f} hit {sp} {unit(src)} | health after {hp}/{mx} | healing asked {ask} ({100*ask/mx:.0f}% of max) | next 3 s: {hits[0]} hits, {hits[1]} health lost, {hits[2]} absorbed | health % {' '.join(f'{(x-t)/1000:.0f}s:{h}' for x,h in hs)} | {'DIED' if dead else 'lived'}")
