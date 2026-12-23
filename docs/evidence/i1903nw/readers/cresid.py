# reference hits: actual critical share less the chance the known ratings give; then the buffs the rest follows
import sys; sys.path[:0]=['/tmp/nw/r']
import numpy as np
from st import *
def tl(a,sid):
    # a removebuff and an applybuff at one time is a gain of three: the stack goes on from the one before
    n=0;o=[];ev=sorted((x for x in a if x[2]==sid),key=lambda x:x[0]);keep=(-1,0)
    for x in ev:
        if x[1]=='removebuff': keep=(x[0],n); n=0
        elif x[1]=='applybuff': n=min(20,keep[1]+3) if abs(x[0]-keep[0])<.02 and keep[1] else 1
        elif x[1] in('applybuffstack','removebuffstack'): n=x[3]
        o.append((x[0],n))
    return [x[0] for x in o],[x[1] for x in o]
def at(T,t):
    i=bisect.bisect_right(T[0],t-.001)-1; return T[1][i] if i>=0 else 0
def pct(r):
    r/=46.; 
    return r if r<30 else 30+(r-30)*.9 if r<40 else 39+(r-40)*.8
S={'Shaman-Elemental':(885,{77478:15,298765:15,188389:20,45297:25,188443:25},{118522:7.5}),
'Warrior-Arms':(1155,{446005:15,50622:15,845:15,262115:15,388539:15,315961:25,1300660:25,7384:25},{}),
'Rogue-Subtlety':(1058-0,{319175:5,319190:5,1269565:5,282449:5,1269560:5,280720:5},{})}
RT={1297663:70,1307910:378,1295899:52,1292299:344}
for s,(base,fl,pc) in S.items():
  for lab,src in(('ref',[D['ref']['26968381'][s]]),('oth',[X[s] for r,X in D['ref'].items() if s in X and r not in('26968381','27596246')])):
    Y=[];B=[];E=[];sp=[]
    for p in src:
        T=tl(p['a'],1310414)
        for x in p['d']:
            if x[1] not in fl or x[7] or not x[8]: continue
            b={int(q) for q in x[8].split('.') if q}
            e=fl[x[1]]+pct(base+35*at(T,x[0])+sum(v for q,v in RT.items() if q in b))+sum(v for q,v in pc.items() if q in b)
            Y.append(100.*x[3]);E.append(e);B.append(b);sp.append(x[1])
    if not Y: continue
    Y=np.array(Y);E=np.array(E);R=Y-E
    ST=[at(tl(p['a'],1310414),t+.5) for p in src for t in sorted({int(x[0]) for x in p['d']})]
    print('mean stacks per combat second %.2f'%np.mean(ST))
    print('==',s,lab,len(Y),'actual %.1f expected %.1f'%(Y.mean(),E.mean()),{i:round(R[np.array(sp)==i].mean(),1) for i in fl if (np.array(sp)==i).any()})
    al=[q for q in set().union(*B) if .04<sum(q in b for b in B)/len(B)<.96]
    X=np.array([[1.]+[q in b for q in al] for b in B],float)
    P=np.linalg.pinv(X.T@X); c=P@X.T@R; se=(np.diag(P)*2400)**.5
    print('  const %.1f'%c[0]); 
    for i in sorted(range(1,len(al)+1),key=lambda i:-abs(c[i]/se[i]))[:9]: print('  ',al[i-1],N.get(al[i-1]),'coef %.1f+-%.1f mean %.2f'%(c[i],se[i],X[:,i].mean()))
print('== reference state over hits at 8+ creatures (5 s windows)')
for s in S:
  for lab,src in(('ref',[D['ref']['26968381'][s]]),('oth',[X[s] for r,X in D['ref'].items() if s in X and r not in('26968381','27596246')])):
    c=C.Counter();n=0;st=0;v=0
    for p in src:
        T=tl(p['a'],1310414)
        for w in wins(p,8,40,L,True):
            for x in w[4]:
                if x[7] or not x[8]: continue
                n+=1; st+=at(T,x[0]); v+=x[3]
                for q in x[8].split('.'):
                    if q: c[int(q)]+=1
    if n: print(s,lab,n,'crit %.1f stacks %.2f'%(100*v/n,st/n),{q:round(c[q]/n,2) for q in(118522,1297663,1307910,1317581,1292299,1236994,1295132,1264297,32182,2825)})
