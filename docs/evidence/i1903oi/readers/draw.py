# per key of 24460440: the first draw, the stand, and between 7 s and the first draw what the puller waited for and the way of the dealers off it
import sqlite3,json,sys,collections as C,statistics as S
for n,db in(('i1903od','../../i1903od/work/od.sqlite'),('i1903oi','i1903oi.sqlite'),('i1903oh','i1903oh.sqlite')):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; F=[];G=[]; W=C.Counter(); A=0; print('#',n)
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        f=s=None; ahead=0
        for t,ft,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and subsystem='Group' order by t",(run,inst,st+5000,st+130000)):
            j=json.loads(p); r=j.get('result')
            if ty=='chain' and r=='draw' and not f: f=(t-st)/1000
            if ty=='chain' and r=='member_wait' and j.get('why')=='ahead' and not f: ahead+=1
            if ty=='burst_window' and r=='stood' and j.get('anchor')=='stand' and not s: s=(t-st)/1000
            if not f and ft=='lead': W[ty+' '+','.join(f'{k}={v}' for k,v in j.items() if k in('what','why','who','cause','result'))]+=1
        bad=d.execute("select count(*) from event_row where run_id=? and instance_id=? and type='chain' and payload like '%\"ahead\"%' and t between ? and ?",(run,inst,st,st+70000)).fetchone()[0]
        F.append(f or 99); G.append((s or 99)-(f or 99)); print(f'  key {inst}: first draw {f}, stand {s}, between {(s or 0)-(f or 0):.1f}; left ahead before it {ahead}, in all {bad}')
    print(' median first draw %.1f, draw to stand %.1f'%(S.median(F),S.median(G)),dict(W))
