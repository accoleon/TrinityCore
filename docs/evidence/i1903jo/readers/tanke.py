import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
for f in sys.argv[1:]:
  H=C.Counter()
  for n,P in pickle.load(open(f,'rb')).items():
    T=pos(P)['tank']; E={}
    for e in P['enemy']:
        if e[2]==EFFIGY and e[1]=='enemy_cast_begin': E.setdefault(e[3],[(e[5]['caster_x'],e[5]['caster_y']),e[0]-2,e[0]])
    for x in P['done']:
        if x[4]==EFFIGY:
            g=int(x[5].split('-')[-1],16)
            for k in E:
                if int(k)==g: E[k][2]=max(E[k][2],x[0])
    for k,(xy,a,b) in E.items():
        if a>70: continue
        r=[]
        for i in range(int(a),int(b)+1):
            p=near(T,i+.5)
            if p: y=((p[1]-xy[0])**2+(p[2]-xy[1])**2)**.5; r.append(round(y)); H['<=5' if y<=5 else '<=8' if y<=8 else '<=12' if y<=12 else '>12']+=1
        print(n,round(a),r)
  print(f,H)
