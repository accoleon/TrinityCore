import importlib.util,importlib.machinery,sys,sqlite3,json,bisect,math,collections as C,statistics as S
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
LOGS=('23320902','23351536','24953478','27648502','26968381','26019547','26582959')
D='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
OURS=('pb','pg','oy','ox','pu')
def med(x): return round(S.median(x),1) if x else None
def q(x,p): x=sorted(x); return round(x[min(len(x)-1,int(len(x)*p))],1) if x else None
def keys(p,route='blood',path=None):
    d=sqlite3.connect(f'file:{path or D+p+".sqlite"}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st,en in d.execute('select id,instance_id,started_ms,ended_ms from keystone_run where run_id=? and route=? order by instance_id',(rn,route)).fetchall():
        m=d.execute('select guid,spec,role,name from keystone_member where keystone_run=?',(k,)).fetchall()
        e2=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0]
        yield d,rn,i,st,min(en or e2,e2),m
import zstcache
from pathlib import Path
R=Path('/home/accoleon/wowmidnight-runtime')
SETS={'pu':R/'evidence/i1903pu-echoes/wave','qf':R/'evidence/i1903qf-set/wave','qm':R/'evidence/i1903qm-warrior/wave','qa':R/'evidence/i1903qa/wave','qn':R/'evidence/i1903qn-totems/wave'}
def opendb(p):
    p=Path(p)
    if p.is_dir(): p=p/'bots-events.sqlite.zst'
    if str(p).endswith('.zst'): p=zstcache.materialize(p,R)
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); return d
