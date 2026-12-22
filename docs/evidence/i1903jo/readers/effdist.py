"""effdist.py PKL [PARTY..]: from each accepted Effigy order: the dealer's yards (centre) to the Effigy each second, * a single-target strike on it that second"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
D=pickle.load(open(sys.argv[1],'rb')); tot=C.Counter(); n1=0; first=[]; reach=[]
for n in sys.argv[2:] or D:
    P=D[n]; dp=pos(P); xy={int(e[3]):(e[5]['caster_x'],e[5]['caster_y']) for e in P['enemy'] if e[2]==EFFIGY and e[1]=='enemy_cast_begin'}
    dead={}
    for x in P['done']:
        if x[4]==EFFIGY and x[6]: dead[int(x[5].split('-')[-1],16)]=x[0]
    for m in ('Outlaw','Feral','Arms'):
        for t,mm,k,d in P['other']:
            if mm!=m or k!='controller.order' or d.get('kind')!='target' or d['state']!='accepted' or d.get('target_entry')!=EFFIGY or t>70: continue
            g=int(d['target_guid']) if d.get('target_guid') else None
            if g not in xy: continue
            e=dead.get(g,t+15); r=''; a=b=None
            for i in range(int(min(e-t+1,18))):
                p=near(dp[m],t+i); y=((p[1]-xy[g][0])**2+(p[2]-xy[g][1])**2)**.5 if p else -1
                h=sum(x[3] for x in P['done'] if x[1]==m and x[4]==EFFIGY and t+i<=x[0]<t+i+1)>=60000
                r+=f"{y:.0f}{'*' if h else ''} "
                if h and a is None: a=i
                if 0<=y<=6 and b is None: b=i
            first.append(a if a is not None else 18); reach.append(b if b is not None else 18)
            if len(sys.argv)>2 or 0: print(n,m,round(t,1),r)
            elif n in('ib','jb','jd','ja'): print(n,m,round(t,1),r)
print('orders',len(first),'seconds to within 6 yd, median',med(reach),'to the first strike of 60 thousand',med(first), 'never',sum(x==18 for x in first))
