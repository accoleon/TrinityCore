import math,itertools
from comp import sp,route,N
from proj import RT,RO,HP
OFF={492:0,469:0,458:0,478:0,453:0,498:0,479:0,480:0}
for k in OFF: OFF[k]=sp[11000000+k][1:3]
CR={k:v for k,v in sp.items() if v[0] in HP}
carry={i for l in route.values() for i,b in l if b}; onr={i for n,l in route.items() if n<16 for i,_ in l}
R=13
def woken(a,b,dead):
    out=[]
    dx,dy=b[0]-a[0],b[1]-a[1];L=dx*dx+dy*dy
    for i,(e,x,y,mt) in CR.items():
        if i in dead: continue
        t=max(0,min(1,((x-a[0])*dx+(y-a[1])*dy)/L)) if L else 0
        if math.hypot(a[0]+t*dx-x,a[1]+t*dy-y)<=R: out.append(i)
    return out
def danger(i): e=CR[i][0]; return HP[e]/1e6*(RT[e]*.35+RO[e])/1e3
def cnt(i): return 2 if i in carry or i not in onr else 1
def cold(i): return 1 if i in onr else 2
def seq(rule,start=(4155,-5077),n=6):
    dead={i for p,l in route.items() if p<=12 for i,_ in l}|{11000565}
    pos=start;left=dict(OFF);out=[];yd=0;fight=[]
    for _ in range(n):
        def key(k):
            w=woken(pos,left[k],dead); d=math.dist(pos,left[k])
            beside=any(math.dist(CR[i][1:3],left[k])<=R for i in carry-dead)
            if rule=='old': return (sum(cold(i) for i in w),d)
            if rule=='health': return (beside,round(sum(HP[CR[i][0]]/1e6*cnt(i) for i in w)),d)
            if rule=='danger': return (beside,round(sum(danger(i)*cnt(i) for i in w)),d)
            return (0,round(sum(danger(i)*cnt(i) for i in w)),d)
        k=min(left,key=key); kk=key(k)[:-1]; alt={q:key(q) for q in left}; w=woken(pos,left[k],dead); yd+=math.dist(pos,left[k]); dead|=set(w)
        out.append((k,kk,[f"{N[CR[i][0]]}{i-11000000}{'c' if i in carry else ''}" for i in w])); fight+=w; pos=left.pop(k)
    return out,round(yd),len(fight),round(sum(danger(i) for i in fight))
if __name__=='__main__':
    for R in (13,16):
        for st_ in ((4155,-5077),(4144,-5129)):
            for r in ('old','health','sur'):
                o,yd,n,d=seq(r,st_); print('## R',R,st_,r,[x[0] for x in o],'yd',yd,'creatures',n,'danger',d)
                for x in o:
                    if x[2] or x[1][-1]: print('   ',x)
