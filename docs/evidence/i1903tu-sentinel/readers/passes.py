"""passes.py logs.pkl [YD]: every pass of a logged member within YD yd (default 4) of a landing spot of 1235623 while its tornado lives (0 to 90 s), one line each: age, nearest distance, seconds inside, gap between the two placed events round it, struck or not, and every cast from 2 s before to 1 s after."""
import pickle,sys,math,bisect
from geo_lib import at
R=pickle.load(open(sys.argv[1],'rb')); Y=float(sys.argv[2]) if len(sys.argv)>2 else 4
n=0
for r,o in sorted(R.items()):
    S=[(c,at(o['P'][u],b,5000),u) for b,c in zip(o['beg'],o['cast']) for u in o['P']]
    for u,v in o['P'].items():
        for c,p,w in S:
            if not p: continue
            cur=None
            for t in range(int(c),int(min(o['dur'],c+90000)),100):
                q=at(v,t,1500); d=math.dist(p,q) if q else 99
                if d<Y:
                    if cur and t-cur[1]<=300: cur[1]=t; cur[2]=min(cur[2],(d,t))
                    else:
                        if cur: out(cur)
                        cur=[t,t,(d,t)]
                        def out(cur,u=u,v=v,c=c,w=w,o=o,r=r):
                            global n; n+=1
                            d,t=cur[2]; k=bisect.bisect_left(v,(t,)); st=[s for s in o['st'] if s[1]==u and abs(s[0]-t)<4000]
                            print(r,o['sp'][u][1][:6],f'+{t/1000:.1f} age {(t-c)/1000:.1f} spot of {o["sp"][w][1][:6]}{"(own)" if u==w else ""} nearest {d:.1f} yd, inside {(cur[1]-cur[0])/1000+.1:.1f} s, events {(v[k][0]-v[k-1][0])/1000:.1f} s and {math.dist(v[k][1:3],v[k-1][1:3]):.0f} yd apart',"STRUCK" if st else "",'|',', '.join(f'{(x[0]-t)/1000:+.1f} {x[3]}' for x in o['cs'] if x[1]==u and x[2]=="cast" and t-2000<x[0]<t+1000)[:200])
            if cur: out(cur)
print(n,'passes')
