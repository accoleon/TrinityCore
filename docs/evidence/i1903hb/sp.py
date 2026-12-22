"""speed of the recorded walks back"""
import g,math,statistics as S
g.FILES=[(x,x+'.pkl') for x in('p50','p5','p6','c1','c2','c3','n1')]
v=[]
for q in g.gathers(1):
    R=q['R'];tk=q['tank'];r=[t for t,gg,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=q['t0']]
    if not r: continue
    P=[(t,x,y) for t,gg,k,x,y,d in R if gg==tk and x and r[0]<=t<=r[0]+3]
    if len(P)>2: v.append(sum(math.dist(a[1:],b[1:]) for a,b in zip(P,P[1:]))/(P[-1][0]-P[0][0]))
print('yd/s in the 3 s after the turn',round(S.median(v),1),[round(x,1) for x in sorted(v)])
