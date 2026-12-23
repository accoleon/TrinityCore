import pickle,itertools
A={n:pickle.load(open('/tmp/qx/tankrows'+x+'.pkl','rb')) for n,x in(('qr',''),('qf','qf'))}
def sim(q,f,s,top):
    out=[]
    for k,g in itertools.groupby(q,key=lambda r:r['k']):
        g=list(g); R=g[0]['reach']; w=300.
        for r in g:
            at=min(top,max(f,f+s*r['x'])); out.append((r['n'],r['lost'],r['raw']*R*at,r['raw'],r['lv']))
            seen=min(3,max(.02,r['lost']/(r['raw']*at))); R=(R*w+seen*r['n'])/(w+r['n']); w=min(600,w+r['n'])
    return out
def rep(o):
    n=sum(x[0] for x in o); b=lambda o:sum(x[0]*x[1] for x in o)/max(1,sum(x[0]*x[2] for x in o))
    return 'rms %.1f bias %.2f light %.2f mid %.2f big %.2f'%((sum(x[0]*((x[1]-x[2])/1e3)**2 for x in o)/n)**.5,b(o),b([x for x in o if x[3]<2.5e5]),b([x for x in o if 2.5e5<=x[3]<4.5e5]),b([x for x in o if x[3]>=4.5e5]))
for g in((.45,3,1.25),(.45,2.5,1.25),(.45,2,1.25),(.45,1.5,1.25),(.45,1,1.25),(.6,1,1.25),(1,0,1.25)):
    for n in A: print(g,n,' +20',rep([x for x in sim(A[n],*g) if x[4]==20]),' +24',rep([x for x in sim(A[n],*g) if x[4]==24]))
