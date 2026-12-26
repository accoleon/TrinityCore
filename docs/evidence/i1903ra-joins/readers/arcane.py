"""Damage per second of keys to second 420 by spec, and Mirror Image presses. arcane.py NAME=ARCHIVE..."""
import sqlite3,sys,json,statistics as S,collections as C,math
for a in sys.argv[1:]:
    n,p=a.split('=',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    D=C.defaultdict(list); BR=C.defaultdict(list); T=[]; pr=[];gate=C.Counter();back=0
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id',(R,)).fetchall():
        tot=0
        for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(k,)).fetchall():
            v=(c.execute('select sum(amount) from damage_done where run_id=? and instance_id=? and guid=? and t between ? and ?',(R,i,g,s,s+420000)).fetchone()[0] or 0)/420e3
            D[sp].append(v); BR[sp,rt].append(v); tot+=v
        T.append(tot)
        for t,g,ty,pl in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and ((feature='rotation' and payload like '%\"gate\"%') or type like 'cooldown%' or type='cast' or (feature='way' or type like 'way%'))",(R,i,s,s+420000)):
            j=json.loads(pl)
            if j.get('why')=='summon': gate[j.get('spell')]+=1
            if j.get('step')=='back' or j.get('result')=='back' or j.get('what')=='back': back+=1
    print(n,'party k/s mean %.0f median %.0f'%(S.mean(T),S.median(T)),'| spec: '+'  '.join(f"{sp}:{S.mean(v):.0f}(n{len(v)})" for sp,v in sorted(D.items())),'| arcane by route '+' '.join(f"{r[-8:]}:{S.mean(v):.0f}/{len(v)}" for (sp,r),v in sorted(BR.items()) if sp==62),'| summon gate',dict(gate),'back',back)
