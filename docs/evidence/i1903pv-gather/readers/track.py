# Both sides, second by second: the tank's place, walked yards, creatures near it and following it, distances of the others.
from base import *
import math
nmx=dict(d.execute('select id,name from unit'))
R=[]
def key(n,inst,st,m,lo=0,hi=50,pr=True):
    tr={s:[((t-st)/1e3,x/100,y/100,z/100,100*h/max(1,mh)) for t,x,y,z,h,mh in d.execute('select t,x,y,z,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,st-15000,st+70000))] for s,g in m.items()}
    cs=C.defaultdict(list)
    for t,u,x,y,hp,fl in d.execute('select t,unit,x,y,hp,flags from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,inst,st-3000,st+70000)): cs[u].append(((t-st)/1e3,x/100,y/100,hp))
    def at(v,t,w=1.6):
        p=min(v,key=lambda r:abs(r[0]-t)) if v else None
        return p if p and abs(p[0]-t)<=w else None
    out={}
    prev=None
    for s in range(lo,hi):
        T=at(tr['Brew'],s)
        if not T: continue
        w=math.dist(T[1:3],prev[1:3]) if prev else 0; prev=T
        q=[math.dist(T[1:3],p[1:3]) for v in cs.values() for p in [at(v,s)] if p and p[3]>0]
        out[s]=(T,w,sum(x<=8 for x in q),sum(x<=15 for x in q),len(q),{k:round(math.dist(T[1:3],p[1:3])) for k in('HPal','Arc','Sub','Demo') for p in [at(tr[k],s)] if p})
        if pr: print(' %d (%.0f,%.0f,%.0f) hp%d +%.1f in8 %d in15 %d of %d | %s'%(s,T[1],T[2],T[3],T[4],w,*out[s][2:5],out[s][5]))
    return out
if __name__=='__main__':
    for n,k in enumerate(K,1):
        if len(sys.argv)<=2 or str(n) in sys.argv[2].split(','): print('=== key',n); key(n,*k)
