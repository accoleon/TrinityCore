"""gaps.py KEYS PICKLES: per key every stretch the tank's own party is out of combat (keys.py classes), positions of members"""
import sys,os,json,math,collections as C
sys.path.insert(0,__import__("os").path.join(__import__("os").path.dirname(__import__("os").path.abspath(__file__)),"../../i1903mj/readers"))
sys.argv=[sys.argv[0]]+sys.argv[1:]
import mj,keys
W=sys.argv[2]
for P in mj.load(W,sys.argv[1].split(',')):
    o=keys.build(P);cl=o['cls'];tank=next(g for g,x in P['mem'].items() if mj.role(x)=='tank')
    pos=[(e[0],e[5],e[6]) for e in P['ev'] if e[1]==tank and e[5] is not None]
    def at(t):
        import bisect
        i=bisect.bisect_left(pos,(t,));return pos[min(i,len(pos)-1)][1:]
    print('==',P['s'],round(o['end']),C.Counter(cl),'kills',{k:v and tuple(map(round,v)) for k,v in o['kill'].items()})
    i=0;n=int(o['end'])
    while i<n:
        if cl[i]=='fight':i+=1;continue
        j=i
        while j<n and cl[j]!='fight':j+=1
        k=C.Counter(cl[i:j]);a,b=at(i),at(j)
        pth=sum(math.dist(x[1:],y[1:]) for x,y in zip([p for p in pos if i<=p[0]<=j],[p for p in pos if i<=p[0]<=j][1:]))
        nx=min(((abs(v[0][0]-j),r) for r,v in o['pulls'].items()),default=None)
        print(f"{i}-{j} {j-i}s walk {k['walk']} wait {k['wait']} rec {k['recover']} way {pth:.0f} yd straight {math.dist(a,b):.0f} | {a[0]:.0f},{a[1]:.0f} -> {b[0]:.0f},{b[1]:.0f} | near route pull {nx}")
        i=j
