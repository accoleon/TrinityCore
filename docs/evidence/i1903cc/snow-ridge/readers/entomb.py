from common import *
import subprocess,re,math
# entombed at the wind's start: episodes and deaths from winds.py, over the minutes from the snow's first hit to the end of what winds.py reads; Blessing of Freedom casts beside it
def mins(n,rn): return sum((k.hi-k.snow)/60000 for k in keys(n,rn) if k.snow)
def free(n,rn):
    c=0
    for k in keys(n,rn):
        if k.snow: c+=k.q("select count(distinct t/1000) from event_row where run_id=? and instance_id=? and feature='metrics' and type='aura' and payload like '%\"apply\"%' and json_extract(payload,'$.spell')=1044 and t between ? and ?",rn,k.inst,k.snow,k.hi)[0][0]
    return c
def epi(rn=None):
    o=subprocess.run(['uv','run','--quiet','--with','click','python','winds.py']+([str(rn)] if rn else []),capture_output=True,text=True).stdout
    return o
o=epi()
R=[]
for l in o.splitlines():
    m=re.search(r"^(\S+).*?\('entombed', 'episodes'\): (\d+)",l); d=re.search(r"\('entombed', 'dead'\): (\d+)",l); f=re.search(r"\('free', 'episodes'\): (\d+)",l)
    if m: R.append((m[1],int(m[2]),int(d[1]) if d else 0,int(f[1]) if f else 0))
print(R)
base=[(n,rn) for n,rn in SETS]; 
for n,rn in base+[(LIVE,int(a)) for a in sys.argv[1:]]: print(n[-6:],rn,'%.0f min'%mins(n,rn),'Freedom applied',free(n,rn))
