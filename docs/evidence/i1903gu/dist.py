"""Every spawn hit before The Hoardmonger's pull: its place from four sources (stand_pack tracks, own cast rows, its swings on a
member, melee swings of a member on it) against the tank's place (any row of the tank) each second from first hit to death."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
MELEE={0}
def build(n):
    o=load(n); fd=min([t for t,_ in o.deaths if t>0],default=1e9)
    tk=[(t,x,y) for t,g,k,x,y,p in o.ev if g==o.tank and x and k not in('timeline/enemy_cast',)]
    tt=[a[0] for a in tk]
    def tank(t,w=2.5):
        i=bisect.bisect(tt,t); c=[tk[j] for j in(i-1,i) if 0<=j<len(tk) and abs(tk[j][0]-t)<=w]
        return min(c,key=lambda a:abs(a[0]-t)) if c else None
    pos=C.defaultdict(list)
    for e in NAME:
        T,_,_=tracks(o,e)
        for g,tr in T.items(): pos[g]+= [(r[0],r[1],r[2],'pack') for r in tr]
        for g in o.entry:
            if o.entry[g]!=e: continue
            for t,b,p in o.casts.get((e,int(g.rsplit('-',1)[1],16)),[]):
                if 'caster_x' in p:
                    pos[g].append((t,p['caster_x'],p['caster_y'],'cast'))
    for t,g,k,x,y,p in o.ev:
        if k=='damage/taken' and p['kind']=='melee' and p['source_entry'] in NAME and x: pos[p['source_guid']].append((t,x,y,'swing'))
    for q in pos.values(): q.sort()
    out=[]
    for g,e in o.entry.items():
        if e not in NAME: continue
        f=o.first[g]; d=o.dead.get(g,o.last[g]); v=pos.get(g,[]); ts=[a[0] for a in v]; ser=[]
        # an Effigy never moves: one place
        if e==245567 and v:
            c=[a for a in v if a[3] in('cast','pack')]
            if c: v=[(0,c[0][1],c[0][2],'fixed')]; ts=None
        for s in range(0,int(d-f)+1):
            t=f+s; k=tank(t)
            if not k: ser.append(None); continue
            if ts is None: a=v[0]
            else:
                i=bisect.bisect(ts,t); c=[v[j] for j in(i-1,i) if 0<=j<len(v) and abs(v[j][0]-t)<=2.5]
                if not c: ser.append(None); continue
                a=min(c,key=lambda a:abs(a[0]-t))
            ser.append((math.hypot(a[1]-k[1],a[2]-k[2]),a[1],a[2],k[1],k[2],a[3]))
        out.append(dict(p=n,e=e,g=g,first=f,dead=o.dead.get(g),end=d,ser=ser,before=f<fd,fd=fd))
    return out
if __name__=='__main__':
    R=[]
    for n in PARTIES: R+=build(n)
    pickle.dump(R,open('/tmp/gu/dist.pkl','wb'))
