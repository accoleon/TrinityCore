"""The logged group: stretches of a member more than YD from its fighting tank. logsep.py PKL YD MINSEC UNTIL"""
import pickle,sys,math,bisect,collections as C
o=pickle.load(open(sys.argv[1],'rb')); YD,MS,UN=map(float,sys.argv[2:5]); pl=o['players']; pos=o['pos']
T=next(k for k in pl if pl[k]['role']=='tank')
fight=sorted(t for t,e in o['DamageTaken','Friendlies'] if e.get('targetID') in pl)
def at(k,t,tol=1.6):
    v=pos.get(f'{k}.0') or []; i=bisect.bisect_left(v,[t]); b=None
    for j in(i-1,i):
        if 0<=j<len(v) and abs(v[j][0]-t)<=tol and (b is None or abs(v[j][0]-t)<abs(b[0]-t)): b=v[j]
    return b and (b[2],-b[1])
def fights(t): i=bisect.bisect_left(fight,t-3); return i<len(fight) and fight[i]<=t+1.5
far={}; out=[]
s=0.
while s<UN:
    a=at(T,s)
    if a and fights(s):
        for k in pl:
            b=at(k,s) if k!=T else None
            if b and math.dist(a,b)>YD:
                f=far.get(k); d=math.dist(a,b)
                if f and s-f[1]<=2: f[1]=s; f[2]=max(f[2],d); f[4]=b; f[5]=a
                else:
                    if f: out.append((k,f))
                    far[k]=[s,s,d,b,b,a]
    s+=.5
out+=far.items()
print(sys.argv[1].split('/')[-1])
for k,f in sorted(out,key=lambda x:x[1][0]):
    if f[1]-f[0]>=MS: print(f"  {f[0]:6.1f}-{f[1]:6.1f} ({f[1]-f[0]:.0f}s) {pl[k]['role']:6}{pl[k]['spec']:20} max {f[2]:.0f} from ({f[3][0]:.0f},{f[3][1]:.0f}) to ({f[4][0]:.0f},{f[4][1]:.0f}) tank ({f[5][0]:.0f},{f[5][1]:.0f})")
