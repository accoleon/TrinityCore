"""ref21.py OUT: the +21 log 22980036 in ref.py's dump form"""
import sys; sys.path.insert(0,'/tmp/qw/x/r'); import ref
_r=ref.fight
import os,importlib.util,importlib.machinery
def fight():
    os.environ.setdefault("PYTHONDONTWRITEBYTECODE","1"); sys.path.insert(0,ref.ROOT+"/tools/lib"); sys.path.insert(0,ref.ROOT+"/tools/mplus-compare")
    l=importlib.machinery.SourceFileLoader("mc",ref.ROOT+"/tools/mplus-compare/mplus-compare"); s=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(s); sys.modules["mc"]=m; l.exec_module(m)
    from pathlib import Path
    r=m.resolve_ref("22980036",m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")))
    e=r.events
    def ev(k,*a,**w):
        try: return e(k,*a,**w)
        except m.Fail as x: print(k,a,'not cached'); return []
    r.events=ev; return m,r
ref.fight=fight; ref.dump(sys.argv[1])
