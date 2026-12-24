# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
import sys,math,importlib.util,importlib.machinery,bisect
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-ref')
L=importlib.machinery.SourceFileLoader('mref','/home/accoleon/wowmidnight/tools/mplus-ref/mplus-ref'); sp=importlib.util.spec_from_loader('mref',L); m=importlib.util.module_from_spec(sp); sys.modules['mref']=m; L.exec_module(m)
import corridor as cor
from pathlib import Path
mpc=m.load_tool("mplus_compare", m.COMPARE)
S=(4248.94,-5165.72)
def seg(a,b,p):
    dx,dy=b[0]-a[0],b[1]-a[1]; n=dx*dx+dy*dy; f=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/n)) if n else 0
    return math.dist(p,(a[0]+f*dx,a[1]+f*dy))

cache=mpc.WclCache(m.runtime_root()/"cache"/"warcraftlogs")
P=[(4161.43,-5116.5),(4167.58,-5133.18),(4194.32,-5151.53),(4162.13,-5090.81),(4166.99,-5071.39)]
for run in (26968381,26976463,26582959,27177711,27217303,27263458):
    ref=mpc.resolve_ref(str(run),cache); tank=ref.by_role("tank"); tr=cor.tracks(ref)
    actors,_=ref.master()
    # when Hoardmonger first is hit and spirit contacts
    for p,sm in sorted(tr.items(),key=lambda k:k[0] not in tank):
        sm=sorted(sm); best=min(((math.dist((x,y),S),t,x,y) for t,x,y,h in sm),default=None)
        line=min(((seg(a[1:3],b[1:3],S),a[0],b[0]) for a,b in zip(sm,sm[1:]) if math.dist(a[1:3],b[1:3])<60),default=None)
        near=[(round(t),round(math.dist((x,y),S),1)) for t,x,y,h in sm if math.dist((x,y),S)<32]
        print(run,'TANK' if p in tank else 'member',actors.get(p,{}).get('subType') if isinstance(actors.get(p),dict) else p,'sample min %.1f yd @%.0fs (%.0f,%.0f)'%best,'| line between samples min %.1f (%.0f-%.0fs)'%line,'| n<32yd',len(near),near[:8] if p in tank else '')
