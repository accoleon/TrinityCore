# the last N seconds of a member that dies: damage, healing, its own casts, the healer's casts, by second; then the ready kit
import sqlite3,sys,json,collections as C
from spdmgn import SPN
def dump(p,key,sec,span=14,verbose=True):
    d=sqlite3.connect(f'file:../db/{p}.sqlite?mode=ro',uri=True)
    rn,inst,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(key,)).fetchone()
    mem={g:(SPN.get(s,s),r) for g,s,r in d.execute('select guid,spec,role from keystone_member where keystone_run=?',(key,))}
    g,t=d.execute(f"select guid,t from damage_taken where run_id=? and instance_id=? and killed=1 and guid in ({','.join(map(str,mem))}) order by abs(t-?) limit 1",(rn,inst,st+sec*1000)).fetchone()
    heal=[x for x,m in mem.items() if m[1]=='healer'][0]; u=d.execute("select id from unit where low=? and entry=0 and guid like 'Player%'",(g,)).fetchone()[0]
    print(f'=== {p} key {key} {(t-st)/1000:.1f} s {mem[g][0]} dies')
    ev=C.defaultdict(list)
    for tt,sp,s,am,ab,hp,mh in d.execute("select t,spell,(select name from unit where id=source),health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and t between ? and ? order by t",(rn,g,t-span*1000,t)):
        ev[(tt-t)//1000].append(f"-{(am or 0)/1e3:.0f}k{f'({ab/1e3:.0f}abs)' if ab else ''} {(s or '')[:9]}:{sp or 'mel'} hp{100*(hp-(am or 0))/mh:.0f}")
    for tt,who,sp,am in d.execute("select t,guid,spell,effective from heal_done where run_id=? and instance_id=? and target=? and t between ? and ? and effective>0 order by t",(rn,inst,u,t-span*1000,t)): ev[(tt-t)//1000].append(f"+{am/1e3:.0f}k {mem.get(who,('?',))[0]}:{sp}")
    for w,l in ((heal,'HEALER'),(g,'self')):
        for tt,ty,pl in d.execute("select t,feature||'.'||type,payload from event_row where run_id=? and guid=? and t between ? and ? and ((feature='rotation' and type in ('cast_verified','cast_refused','defensive_order')) or (feature='cooldown' and type='cast') or (feature='heal' and type='cast') or feature='consumable') order by t",(rn,w,t-span*1000,t)):
            q=json.loads(pl); nm=q.get('name') or q.get('spell'); ev[(tt-t)//1000].append(f"[{l} {ty.split('.')[1]} {q.get('spell')} {q.get('name') or ''}{'>'+str(q.get('target'))[:9] if q.get('target') else ''} {q.get('why') or q.get('result') or ''}]")
    hp=dict(((tt-t)//1000,round(100*h/m)) for tt,h,m in d.execute("select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?",(rn,g,t-span*1000,t)) if m)
    oth=C.defaultdict(list)
    for tt,gg,h,m in d.execute("select t,guid,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t",(rn,inst,t-span*1000,t)):
        if gg!=g and m: oth[(tt-t)//1000].append(f"{mem.get(gg,('?',))[0]}{100*h//m}")
    for s in range(-span,1): print(f'{s:4d} hp{hp.get(s)} | '+' '.join(ev.get(s,[]))+' | '+' '.join(sorted(set(oth.get(s,[])))))
if __name__=='__main__':
    dump(sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),int(sys.argv[4]) if len(sys.argv)>4 else 12)
