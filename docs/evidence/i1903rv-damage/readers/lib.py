import importlib.util,importlib.machinery,sys,sqlite3,collections as C,types
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-compare'); sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-run')
L=importlib.machinery.SourceFileLoader('mc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
mc=types.ModuleType('mc'); mc.__file__=L.path; sys.modules['mc']=mc
exec(compile(open(L.path).read(),L.path,'exec'),mc.__dict__)
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
R={'blood':'nMqTCFLx9XH31vG6#14','log-23320902':'23320902','log-24460440':'24460440','log-24953478':'24953478'}
SP={250:'Blood',65:'HPal',71:'Arms',262:'Ele',261:'Sub',104:'Guardian',257:'HPriest',62:'Arcane',268:'Brew',266:'Demo',263:'Enh',577:'Havoc',1480:'Devourer'}
def ref(route): return mc.resolve_ref(R.get(route,route),mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs'))
def ours(path,route):
    d=sqlite3.connect(f'file:{path}?mode=ro',uri=True); out=[]
    rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,i,st,lv,un in d.execute('select id,instance_id,started_ms,level,unit from keystone_run where run_id=? and route=?',(rn,route)).fetchall() if False else [(a,b,c_,e,None) for a,b,c_,e in d.execute('select id,instance_id,started_ms,level from keystone_run where run_id=? and route=?',(rn,route)).fetchall()]:
        mem={g:(s,n) for g,s,n in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(k,))}
        out.append(types.SimpleNamespace(d=d,k=k,run=rn,inst=i,st=st,lv=lv,mem=mem))
    return out
