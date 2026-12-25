from split import *
R=refside("24953478",hi=1255); N=R['names']
m=next(x for x,s in R['members'].items() if s=='Shaman-Enhancement')
H=[h for h in R['hits'] if h[1]==m and nm(h[2],N)=='Fire Nova']
vb=[c[0] for c in R['casts'] if c[1]==m and nm(c[2],N)=='Voltaic Blaze']
g=[]
for h in H:
    if g and h[0]-g[-1][0]<0.06: g[-1][1].append(h)
    else: g.append((h[0],[h]))
big=[]
for t in vb:
    z=[(round(a-t,2),len(x),max(Counter(h[5] for h in x).values())) for a,x in g if 0<=a-t<1.8]
    if z: big.append((round(t,1),z))
print('VB',len(vb),'last hit',H[-1][0],'with an early burst',len(big)); print(big[:25])
print(Counter(len(x) for t,x in g).most_common(12))
print(Counter(nm(c[2],N) for c in R['casts'] if c[1]==m).most_common(25))
