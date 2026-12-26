import sys,math,collections
from logs import load
runs='22980036 23320902 23351536 24460440 24953478 26019547 26582959 26968381 26976463 27177711'.split()
A=[];Dd=[]
for r in runs:
    o=load(r); act=o['act']; e=o['e']; pl=o['pl']
    B=[i for i,a in act.items() if a.get('name')=='Sentinel of Winter'][0]; C=[i for i,a in act.items() if a.get('name')=='Fractured Shivercore'][0]
    begins=[x['s'] for x in e if x.get('abilityGameID')==1235656 and x['type']=='begincast' and x.get('sourceID')==B]
    def at(a,t,tol):
        v=[x for x in o['pos'].get(a,[]) if abs(x[0]-t)<=tol]; return min(v,key=lambda x:abs(x[0]-t))[1:3] if v else None
    D=lambda p,q:round(math.hypot(p[0]-q[0],p[1]-q[1]),1) if p and q else None
    print('==',r)
    for k in sorted(k for k in o['pos'] if k[0]==C):
        v=o['pos'][k]; p=v[0][1:3]; t0=v[0][0]; t1=v[-1][0]; nb=next((b for b in begins if b>t0-1),None)
        a=D(at((B,0),t0,4),p); s=D(at((B,0),nb,5),p) if nb else None; z=D(at((B,0),t1,5),p)
        if s is not None and nb-t0<40: A.append(s)
        Dd.append(z)
        print('  core',k[1],'(%.0f %.0f)'%(p[1],-p[0]) ,'first %.1f'%t0,'boss yd',a,'| storm in',nb and round(nb-t0,1),'boss yd',s,'| last seen storm%+.1f'%(t1-nb) if nb else '','boss yd',z)
print('at storm',sorted(A)); print('at death',sorted(x for x in Dd if x is not None))
