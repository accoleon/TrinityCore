"""effigy.py DB...: each Starvation Effigy of the first gather: seconds it lived, who struck it; the members' lowest maximum health after it. usage: python3 effigy.py a.sqlite"""
import sqlite3,sys,collections as C,os
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
        sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; out=[]
        mx={g:d.execute('select max(max_hp) from member_sample where run_id=? and guid=? and t between ? and ?',(rn,g,st,st+110000)).fetchone()[0] for g in sp}
        for u,b,e in d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<? order by begin_ms',(rn,i,st+112000)).fetchall():
            if un[u]!='Starvation Effigy': continue
            w=C.Counter()
            for g,a in d.execute('select guid,amount from damage_done where run_id=? and instance_id=? and target=? and t between ? and ?',(rn,i,u,b-500,(e or b)+500)): w[sp.get(g)]+=a or 0
            lo={sp[g]:round(100*(d.execute('select min(max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and hp>0',(rn,g,b,b+20000)).fetchone()[0] or 0)/mx[g]) for g in sp}
            out.append(f"{(b-st)/1000:.0f}+{((e or b)-b)/1000:.1f}s {({q:round(v/1e6,1) for q,v in w.most_common(3)})} max health after {lo}")
        print(os.path.basename(p)[:2],k); [print('    ',x) for x in out]
