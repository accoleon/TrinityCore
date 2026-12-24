"""The +24 logs of Den of Nalorakk as the readers here use them: spawn-matched creatures and where every member stands, world yards, cache only."""
import importlib.machinery,importlib.util,sys,math,bisect
ROOT="/home/accoleon/wowmidnight/"; X="/home/accoleon/wowmidnight-runtime/evidence/i1903db-orders/"
RUNS=("26968381","26019547","26582959","26976463","27177711","27217303","27263458")
def load(n,p):
    l=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,l)); sys.modules[n]=m; l.exec_module(m); return m
sys.path[:0]=[ROOT+"tools/mplus-ref",ROOT+"tools/lib"]
M=load("mplus_ref",ROOT+"tools/mplus-ref/mplus-ref"); C=load("mplus_compare",ROOT+"tools/mplus-compare/mplus-compare")
SPAWNS=M.read_spawns(X+"spawns.tsv"); SPOT={s.id:s for s in SPAWNS}
CACHE=C.WclCache(C.runtime_root()/"cache"/"warcraftlogs")
class Log:
    def __init__(self,run):
        self.run,self.ref=run,C.resolve_ref(run,CACHE); self.log=M.corridor_log(C,self.ref,run,SPAWNS); self.spawn=self.log.spawn
        self.tracks={k:v for k,v in M.cor.tracks(self.ref).items()}; pl=self.ref.players()
        self.members=sorted(pl,key=lambda a:(pl[a]["role"]!="tank",pl[a]["role"]!="healer",pl[a]["spec"])); self.spec={a:pl[a]["spec"] for a in pl}; self.tank=self.members[0]
    def at(self,a,t,tol=3.0):
        """Where member a is at fight second t, between its two samples within tol; None without."""
        v=self.tracks[a]; i=bisect.bisect_left(v,(t,)); p=v[i-1] if i else None; n=v[i] if i<len(v) else None
        p=p if p and t-p[0]<=tol else None; n=n if n and n[0]-t<=tol else None
        if p and n: f=(t-p[0])/(n[0]-p[0]) if n[0]>p[0] else 0; return p[1]+f*(n[1]-p[1]),p[2]+f*(n[2]-p[2])
        return (p or n)[1:3] if p or n else None
def seg(p,way): 
    best=1e9
    for a,b in zip(way,way[1:]):
        dx,dy=b[0]-a[0],b[1]-a[1]; f=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/((dx*dx+dy*dy) or 1))); best=min(best,math.dist(p,(a[0]+f*dx,a[1]+f*dy)))
    return best
SPIRIT=[(4194,-5152),(4168,-5133),(4161,-5116),(4162,-5091),(4167,-5071)]
PAIR=[(4454,-5487),(4459,-5476),(4462,-5468),(4466,-5460),(4470,-5452),(4473,-5436),(4474,-5428),(4476,-5419)]
