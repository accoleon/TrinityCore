"""Every Rimeshatter circle of the Sentinel: who stood in it, and where its 6 s lie against the storm. circles.py SERVER.LOG"""
import re,sys
T={}
rows=[]
for l in open(sys.argv[1],errors='replace'):
    m=re.search(r'\[(\d+)\] Sentinel of Winter \S+ instance (\d+): (.*)',l)
    if not m: continue
    t,i,x=int(m[1]),int(m[2]),m[3]
    if x.startswith('spell start 1235656'): T.setdefault(i,[]).append(t)
    q=re.search(r'Rimeshatter at (\S+) (\S+) ends with (\d+) players',x)
    if q: rows.append((i,t,float(q[1]),float(q[2]),int(q[3])))
for i,t,x,y,n in rows:
    s=[u for u in T.get(i,[]) if u<=t]; u=s[-1] if s else None
    # the storm: 4 s cast, 8 s of the storm; the circle: its last 6 s
    over=u is not None and t-6000<u+12000
    print(f"instance {i:2d} circle {(t-6000)/1e3:.1f}-{t/1e3:.1f} s, members inside {n}, "+(f"storm cast began {(t-u)/1e3:.1f} s before the circle's end" if u else 'no storm before')+(', ends in the storm' if u and t<u+12000 else ''))
