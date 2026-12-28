from q import *
k,a,b,st=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
i,t0=K[k]; ms=members(i,t0); 
print('   t   ',*[f"{nm(m):>14}" for m in ms])
t=a
f=lambda v: v/100 if abs(v)>9000 else v
while t<=b:
    r=[c.execute("select x,y,flags,spell from member_sample where guid=? and t<=? order by t desc limit 1",(m,t0+t*1000)).fetchone() for m in ms]
    print(f"{t:7.1f}",*[f"{f(x[0]):7.1f},{f(x[1]):.0f}" if x else '-' for x in r]); t+=st
