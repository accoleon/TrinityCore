import importlib.machinery, importlib.util, sys, sqlite3, json, statistics as st
from collections import defaultdict, Counter
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib')
L=importlib.machinery.SourceFileLoader('mc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
sp=importlib.util.spec_from_loader('mc',L); mc=importlib.util.module_from_spec(sp); sys.modules['mc']=mc; sys.dont_write_bytecode=True; L.exec_module(mc)
CACHE=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')
REFS=['26968381','26976463','27177711','27217303','27263458','26582959']
TMP='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
SETS=[('lq9',4),('lq10',4),('lq11',4),('lq12',4)]
HOARD=241812; SENT=244100
SNOW={241874,241876,241872,241911,241869,250478}
def ref(r): return mc.resolve_ref(r,CACHE)
def refwin(R):
    A,_=R.master(); ent=lambda i:A.get(i,{}).get('gameID')
    dd=R.events('DamageDone','Friendlies',check=False)
    h=[R.fs(e['timestamp']) for e in dd if ent(e.get('targetID'))==HOARD]
    s=[R.fs(e['timestamp']) for e in dd if ent(e.get('targetID'))==SENT]
    lo=max(h); hi=min(s)
    sn=[R.fs(e['timestamp']) for e in dd if ent(e.get('targetID')) in SNOW and lo<R.fs(e['timestamp'])<hi]
    return lo,min(sn),hi,dd
class Key: pass
def keys(name,run):
    db=sqlite3.connect(f'file:{TMP}{name}.sqlite?mode=ro',uri=True) if '/' not in name else sqlite3.connect(f'file:{name}?mode=ro',uri=True)
    out=[]
    for kid,inst,start in db.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(run,)).fetchall():
        k=Key(); k.db=db;k.set=name;k.run=run;k.inst=inst;k.start=start
        k.members={g:(n,ro) for g,n,ro in db.execute('select guid,name,role from keystone_member where keystone_run=?',(kid,))}
        k.suf=[n for n,ro in k.members.values()][0][-3:] if "i1903cc" in name else [n for n,ro in k.members.values()][0][-2:]
        q=lambda s,*a:db.execute(s,a).fetchall()
        k.q=q
        r=q("select c.end_ms,c.end_by,c.reason,c.end_hp from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and c.run_id=? and u.entry=? order by c.begin_ms desc limit 1",inst,run,HOARD)
        k.end=q('select max(t) from member_sample where run_id=? and instance_id=?',run,inst)[0][0]
        k.hoard=r[0][0] if r and r[0][0] and not r[0][3] else None
        s=q("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and c.run_id=? and u.entry=?",inst,run,SENT)[0][0]
        k.sent=s; k.hi=s or k.end
        k.lo=k.hoard
        if 'i1903cc' in name: k.lo=start; k.hi=min(k.hi,start+700000)
        k.s=lambda t,k=k:(t-k.start)/1000
        k.unit=lambda id,q=q:q('select entry,name from unit where id=?',id)[0]
        if k.lo:
            sn=q(f"select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and c.run_id=? and u.entry in ({','.join(map(str,SNOW-{250478}))}) and c.begin_ms>?",inst,run,k.lo)[0][0]
            k.snow=sn
        else: k.snow=None
        out.append(k)
    return out
LIVE='/home/accoleon/wowmidnight/stacks/active/i1903cc/logs/worldserver/bots-events.sqlite'
