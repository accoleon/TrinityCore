import sqlite3,json,sys,bisect
db,spansf=sys.argv[1],sys.argv[2]; only=sys.argv[3].split(',') if len(sys.argv)>3 else None
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); R=c.execute('select max(run_id) from run').fetchone()[0]
nm=dict(c.execute('select guid,name from bot')); st={}
for t,p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' order by t",(R,)):
    p=json.loads(p)
    if p.get('result')=='running': st.setdefault(p['group'],t)
suf={1:'aa',2:'ab',3:'ac',4:'ad',5:'ba',6:'bb',7:'bc',8:'bd'}
DROP={'kill','keystone_forces','route_skip','claim','release','refused','stand_pack','capacity','walk_plan','hold_spot','engaged','follow','stop','order','stand_focus','cooldown_plan','defensive_hit','soak','priority_enemy','guard_caster','external_wait','external_plan','kick_unassigned','interrupts_short','jump','stop_order','loose_stop','casters_overrun','leader','sync','sight','move_refused','melee_gate','area_hit','open_refused','round','approach','add','secure','unstick','kick_open_need','kick_left_to_reflect','arrive','target'}
for l in open(spansf).read().split('idle spans of 6 s')[1].split('\n')[1:]:
    if not l: continue
    a=[x.strip() for x in l.split('|')]; k=int(a[0][-1]); s=float(a[1]); n=float(a[2])
    if only and a[0][-1] not in only: continue
    T=st[[g for g in st if g.endswith(str(k))][0]]; mem={g:x for g,x in nm.items() if x.endswith(suf[k])}; tank=[g for g,x in mem.items() if x.startswith('Kedrel')][0]
    E=[(((t-T)/1000),g,f,ty,x,y,z,json.loads(p)) for t,g,f,ty,x,y,z,p in c.execute(f"select t,guid,feature,type,x,y,z,payload from event where run_id=? and t between ? and ? and guid in ({','.join(map(str,mem))}) order by t,id",(R,T+(s-4)*1000,T+(s+n+1)*1000))]
    P=[(e[0],e[4],e[5]) for e in E if e[1]==tank and e[4]]
    print(f"\n#### {a[0]} | {s:.0f}+{n:.0f} | {a[3]}")
    out=[]; last=None; seg=None
    for t,x,y in P:
        if last and t-last[0]<0.4: continue
        if last:
            d=((x-last[1])**2+(y-last[2])**2)**.5; v=d/(t-last[0]); m='walk' if v>2 else 'STAND'
            if seg and seg[0]==m: seg[2]=t; seg[3]+=d
            else:
                if seg: out.append((seg[1],f"   tank {seg[0]} {seg[2]-seg[1]:.1f}s {seg[3]:.0f}yd"))
                seg=[m,last[0],t,d]
        last=(t,x,y)
    if seg: out.append((seg[1],f"   tank {seg[0]} {seg[2]-seg[1]:.1f}s {seg[3]:.0f}yd at({last[1]:.0f},{last[2]:.0f})"))
    pr=None;cnt=0
    for t,g,f,ty,x,y,z,q in E:
        if ty in DROP or (ty in('chain',) and q.get('result') in('party_approach','member_wait','wait_point')) : continue
        if f in('damage','heal','cast','resource','kick','aura','defensive','absorb','rotation','death','dispel','cd','missed') : continue
        if f not in ('pull','lead','gate','boon','passage','shelter','recovery','wipe','run','way','hold','forces','prep','floor','cross') and ty not in('died',) and f!='death': continue
        if f=='shelter' and g!=tank and ty!='hold': continue
        r=q.get('result') or q.get('phase') or q.get('hold') or ''
        ex=' '.join(f"{w}={str(q[w])[:46]}" for w in ('hold','why','walk','reason','wait_s','waited_ms','entry','creatures','yd','target_yd','puller_yd','detour_yd','straggler','straggler_yd','pick','within_s','leads','seconds','ms_until_wind','needed_ms','path_yd','means','step','route_pull','boss','use_entry','kind','head_yd','result') if q.get(w) not in(None,'') and not(w=='result'))
        out.append((t,f"{nm[g][:4]} {f}.{ty}:{r} {ex}"))
    out.sort(key=lambda z:z[0])
    lastkey=None;rep=0
    for t,o in out:
        kk=o.split(' ')[1]
        if kk==lastkey and 'tank' not in o: rep+=1
        else: rep=0
        lastkey=kk
        if rep<3: print(f"{t:.1f} {o}"[:260])
