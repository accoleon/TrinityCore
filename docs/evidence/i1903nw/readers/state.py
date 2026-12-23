# by spell at equal state: state.py <spec> <cast> <buff> <dur> <lo> <hi> <haste 0/1> <major 0/1>
import sys; A=sys.argv[:]; sys.path[:0]=['/tmp/nw/r']
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): from blades import *
s=A[1];cast,buff,dur,lo,hi,h,b=map(int,A[2:9]); R={}
for g in('logs','ours'):
    src=[(r[:4],X[s],spans(X[s]['a'],{buff},0)) for r,X in D['ref'].items() if s in X and r!='27596246'] if g=='logs' else []
    if g=='ours':
        for k,X in D['ours'].items():
            q=X[s]['g'];base=t0(q)/1000-X[s]['d'][0][0]; src.append((k,X[s],[(t/1000-base,t/1000-base+dur) for t, in db.execute("select t from event where run_id=3 and guid=? and type='cast_verified' and json_extract(payload,'$.spell')=?",(q,cast))]))
    d=C.defaultdict(lambda:[0,0,0,[]]);n=0;where=[];cn=0
    for r,p,sp in src:
        for w in wins(p,lo,hi,L,0):
            m=w[1]+2.5
            if w[3]!=bool(h) or any(x<=m<y for x,y in sp)!=bool(b): continue
            n+=1;cn+=w[0];where.append((r,w[1],round(w[2]),w[0]))
            for x in w[4]:
                a=d[x[1]];a[0]+=1;a[1]+=x[2];a[2]+=bool(x[3])
                if not x[3] and not x[6]: a[3].append(x[2]/1000)
    R[g]=(d,n); print(g,n,'creatures %.1f'%(cn/n),where[:20])
(a,n),(o,m)=R['logs'],R['ours']; Z=[0,0,0,[]]
print(f"{'':34} {'':8}  k/s logs ours diff | hits/min | noncritical hit k | crit %")
for k in sorted(set(a)|set(o),key=lambda k:(o.get(k,Z)[1]/m-a.get(k,Z)[1]/n))[:int(A[9]) if len(A)>9 else 16]:
    x,y=a.get(k,Z),o.get(k,Z)
    print(f"{str(N.get(k))[:34]:34} {k:8} {x[1]/n/5000:7.1f} {y[1]/m/5000:7.1f} {y[1]/m/5000-x[1]/n/5000:7.1f} | {x[0]*12/n:7.1f} {y[0]*12/m:7.1f} | {S.mean(x[3] or [0]):7.1f} {S.mean(y[3] or [0]):7.1f} | {100*x[2]/max(1,x[0]):.0f} {100*y[2]/max(1,y[0]):.0f}")
