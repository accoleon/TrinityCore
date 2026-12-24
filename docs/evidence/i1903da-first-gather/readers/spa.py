import sys
from lib import *
def tab(s,st,n=36):
    c=collections.defaultdict(lambda:[0,0,0])
    for t,w,ab,a,(nm,u),_ in s.dmg:
        if st<=t<st+n and w in("Arms","Feral","Outlaw"):
            k=(w,s.name(ab)); c[k][1]+=a/1e6
            if nm=="Spirit of Hunger": c[k][0]+=a/1e6; c[k][2]+=1
    return c
L=[tab(refside(r),31) for r in ("26582959","26019547")]
O=[]
q=db(sys.argv[1])
for kid in map(int,sys.argv[2:]):
    s=ourside(kid,sys.argv[1]); x=q.execute("select min(t) from event_row where instance_id=? and type='chain' and json_extract(payload,'$.result')='stand'",(s.inst,)).fetchone()[0]
    O.append(tab(s,(x-s.start)/1000))
    print("key",kid,"spirit",{w[:4]:(round(sum(v[0] for k,v in O[-1].items() if k[0]==w),1),round(sum(v[1] for k,v in O[-1].items() if k[0]==w))) for w in("Arms","Feral","Outlaw")})
keys=set().union(*L,*O)
for w in("Arms","Feral","Outlaw"):
    print("==",w,"[spirit M log | ours]  [all targets M log | ours] hits on spirit")
    R=[]
    for k in keys:
        if k[0]!=w: continue
        a=sum(l[k][0] for l in L)/2; b=sum(o[k][0] for o in O)/len(O); a2=sum(l[k][1] for l in L)/2; b2=sum(o[k][1] for o in O)/len(O); h=sum(l[k][2] for l in L)/2; h2=sum(o[k][2] for o in O)/len(O)
        R.append((abs(a-b)+abs(a2-b2)/6,k[1],a,b,a2,b2,h,h2))
    for _,n,a,b,a2,b2,h,h2 in sorted(R,reverse=True)[:9]: print(f"   {n[:28]:28s} {a:5.1f} | {b:5.1f}   {a2:5.1f} | {b2:5.1f}   {h:.0f} | {h2:.0f}")
