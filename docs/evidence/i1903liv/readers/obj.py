import itertools,math,sys
def sim(H,W,M,on,rate,run,R):
    n=len(M); left=[448872.]*n; alive=[1]*n; at=[0]*len(H); on=list(on); now=0; out=[]
    for h in range(len(H)): at[h]=W[h][on[h]]+1
    while any(alive):
        best=None
        for m in range(n):
            if not alive[m]: continue
            ev=sorted(max(now,at[h]) for h in range(len(H)) if on[h]==m)
            if not ev: continue
            hp=left[m]; t=now; r=0
            for e in ev:
                if r and (e-t)*r>=hp: break
                hp-=(e-t)*r; t=e; r+=rate
            d=t+hp/r
            if best is None or d<best[0]: best=(d,m)
        d,m=best
        for h in range(len(H)):
            if on[h]!=m: left[on[h]]-=rate*max(0,d-max(now,at[h]))
        alive[m]=0; now=d; out.append(d)
        for h in range(len(H)):
            if on[h]==m:
                c=[(W[h][k] if R[h] else math.hypot(M[k][0]-M[m][0],M[k][1]-M[m][1])/run,k) for k in range(n) if alive[k]]
                if c: w,k=min(c); on[h]=k; at[h]=now+1+w
    return sorted(out)
def I(p): return lambda o:sum((n**p)*(b-a) for n,a,b in zip(range(len(o),0,-1),[0]+o[:-1],o))
keys={'life^%.2f'%p:I(p) for p in (1,1.25,1.5,1.75,2)}
for rate in (90000,110000,140000):
    tot={}
    for l in open('waves-in.txt'):
        p=l.split(); n=int(p[1]); M=[(float(p[2+2*i]),float(p[3+2*i])) for i in range(n)]; q=2+2*n; d=int(p[q]); q+=1
        H=[];g=[];R=[]
        for i in range(d): H.append((float(p[q]),float(p[q+1]))); g.append(int(p[q+2])); R.append(int(p[q+3])); q+=5
        if not d: continue
        W=[[max(0,math.hypot(m[0]-h[0],m[1]-h[1])-(40 if r else 6))/8 for m in M] for h,r in zip(H,R)]
        S={on:sim(H,W,M,on,rate,8,R) for on in itertools.product(range(n),repeat=d)}
        ch={'given':S[tuple(g)],**{k:min(S.values(),key=f) for k,f in keys.items()}}
        for k,o in ch.items():
            a=tot.get(k,(0,0,0,0)); alive5=sum(x>5 for x in o)
            tot[k]=(a[0]+sum(o),a[1]+sum(int(x/2.5) for x in o),a[2]+alive5,a[3]+(alive5==3))
    print(rate,{k:(round(a),b,c,e) for k,(a,b,c,e) in tot.items()})
print('(seconds, strikes, totems alive at 5 s, waves with all three alive at 5 s)')
