"""Ours: Tender casts begun with the Tender over 12 yd from the tank - where the members stand, whose interrupt is back, the outcome."""
import sys; sys.path.insert(0,'/tmp/gu')
from lib import *
KCD={57994:12,6552:15,1766:15,106839:15,116705:15}
R={(r['p'],r['g']):r for r in pickle.load(open('/tmp/gu/dist.pkl','rb'))}
tot=C.Counter();near=C.defaultdict(C.Counter);rows=[]
for n in PARTIES:
    o=load(n); pl={g:[(t,x,y) for t,gg,k,x,y,p in o.ev if gg==g and x] for g in o.names}; ti={g:[a[0] for a in v] for g,v in pl.items()}
    kicks=C.defaultdict(list)
    for t,g,p in o.kick: kicks[g].append((t,p))
    dead=C.defaultdict(list)
    for t,g,k,x,y,p in o.ev:
        if k=='death/died': dead[g].append((t,0))
        if k=='death/revived': dead[g].append((t,1))
    def at(g,t):
        i=bisect.bisect(ti[g],t); c=[pl[g][j] for j in(i-1,i) if 0<=j<len(pl[g]) and abs(pl[g][j][0]-t)<4]; return min(c,key=lambda a:abs(a[0]-t)) if c else None
    def alive(g,t):
        a=[z for z in dead[g] if z[0]<t]; return not a or a[-1][1]
    for (e,low),cs in o.casts.items():
        if e!=241814: continue
        for t,b,p in cs:
            if not b or p['spell']!=1241214 or 'caster_x' not in p: continue
            r=next((R[k] for k in R if k[0]==n and int(k[1].rsplit('-',1)[1],16)==low),None)
            if not r or not r['first']-.5<=t<=r['end']: continue
            a=at(o.tank,t)
            if not a: continue
            d=math.hypot(a[1]-p['caster_x'],a[2]-p['caster_y'])
            if d<=12: tot['near']+=1; continue
            M=[]
            for g,nm in o.names.items():
                if g==o.tank: continue
                q=at(g,t); M.append((nm[:4],round(math.hypot(q[1]-p['caster_x'],q[2]-p['caster_y'])) if q and alive(g,t) else None))
            fin=any(not bb and abs(tt-t-2.5)<.5 for tt,bb,_ in cs); it=[(o.names[g][:4]) for t2,g,q in o.kick if q['victim_guid']==low and 0<=t2-t<2.6 and q['result']=='interrupted']
            m=[x for _,x in M if x is not None]; c='no living member seen' if not m else 'nearest %s'%('<=8' if min(m)<=8 else '<=30' if min(m)<=30 else '>30')
            tot['far']+=1; near[c+(' before' if t<r['fd'] else ' after')]['finished' if fin and not it else 'interrupted' if it else 'other']+=1
            rows.append((n,round(t),low,round(d),M,'finished' if fin else it,p['victim'],p['motion'],'since hit %d'%(t-r['first'])))
print(tot); 
for k,v in sorted(near.items()): print(k,dict(v))
for r in rows: print(*r)
