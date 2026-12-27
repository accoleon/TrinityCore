"""sums.py: the set (xea+xeb) beside wtb and all archives: Avatar's deaths, deaths, fights with an order of the tank while a member is held apart or beyond 40 yd of the healer, holds over 40 yd from the healer for over 3 s; Fisher two-sided. Then the facts of the death and of the longest far hold."""
import sys,math,base,sqlite3,statistics as st,random
sys.path.insert(0,'../scripts')
from pack import pack
def fisher(a,b,c,d):
    n=a+b+c+d;r=a+b;k=a+c;C=math.comb;p=lambda x:C(r,x)*C(n-r,k-x)/C(n,k);q=p(a);return min(1,sum(p(x) for x in range(max(0,k-(n-r)),min(r,k)+1) if p(x)<=q*1.0000001))
A=('vra','vrb','wka','wkb','wkc','wta','wtb')
D={};V={}
for d in A+('xea','xeb'):
    dead=f=n=0;v=[];left=[]
    for S in base.keys(d):
        lo,hi,P,_,l,ent=pack(S);n+=1;end=max(b for e,a,b,x in P.values());k=sum(1 for t,g in S['dead'] if t<=lo+end+5);dead+=k;f+=k>0
        last=max(x[0] for x in S['dealt']);cut=not S['boss'] and last-(lo+end)<6
        if not cut: v.append(end)
        kill=[c for c in S['combat'] if S['unit'].get(c[0],(0,))[0]==241869];left.append((S['label'],[(round(c[2]) if c[2] else None,c[3]) for c in kill]))
    D[d]=(n,dead,f);V[d]=v
    if d[0]=='x': print(d,'Avatar combats end',left)
x=[D['xea'][i]+D['xeb'][i] for i in range(3)];al=[sum(D[d][i] for d in A) for i in range(3)]
print('deaths, fights with one: set',x,'wtb',D['wtb'],'archives',al,'p wtb %.2f'%fisher(x[2],28-x[2],D['wtb'][2],28-D['wtb'][2]),'p archives %.2f'%fisher(x[2],28-x[2],al[2],al[0]-al[2]))
print('fights with an order over a member apart (begun.py): set 0/28, archives 8/%d p %.2f'%(al[0],fisher(0,28,8,al[0]-8)))
print('dealer holds over 40 yd off the healer for over 3 s (held.py): set 1/382, logs 0/187 p %.2f, archives 9/1713 p %.2f'%(fisher(1,381,0,187),fisher(1,381,9,1704)))
def perm(a,b,N=20000):
    random.seed(1);o=abs(st.mean(a)-st.mean(b));z=a+b;c=0
    for _ in range(N): random.shuffle(z);c+=abs(st.mean(z[:len(a)])-st.mean(z[len(a):]))>=o-1e-9
    return c/N
u=V['xea']+V['xeb'];print('pack: set n',len(u),'median %.0f mean %.0f'%(st.median(u),st.mean(u)),'wtb median %.0f mean %.0f'%(st.median(V['wtb']),st.mean(V['wtb'])),'p %.2f'%perm(u,V['wtb']),'| xeb alone p %.2f'%perm(V['xeb'],V['wtb']))
