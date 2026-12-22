"""the gain of a change by gather: deaths over the seeds of one gather are one observation; 95% interval by drawing gathers again"""
import ev,random,collections
A=('/tmp/fs/264_dj.dsl','role',{'F':False}); B=('/tmp/fs/264_base.dsl','role',{}); C=('/tmp/fs/264_ns.dsl','role',{}); N=40
if __name__=='__main__':
    rnd=random.Random(1)
    for l in(300,400,500):
        r=ev.table([A,B,C],loads=(l,),seeds=N,show=False); k=lambda v: r[v[0],v[1],str(v[2]),l]
        for name,x,y in(('recorded builds > merged',A,B),('merged > with the change',B,C)):
            a,b=k(x),k(y); m=len(a)//N; assert len(a)==len(b)==m*N
            for what,f in(('a member dies %',lambda z:100*bool(z[5])),('effective k/s',lambda z:z[2]/z[1]/1e3 if z[1] else 0)):
                d=[sum(f(b[s*m+i])-f(a[s*m+i]) for s in range(N))/N for i in range(m)]
                q=sorted(sum(rnd.choice(d) for _ in d)/m for _ in range(4000)); print(f"{l}k {name:26s} {what:16s} {sum(f(z) for z in a)/len(a):6.1f} > {sum(f(z) for z in b)/len(b):6.1f}  change {sum(d)/m:+5.1f} [{q[100]:+.1f}, {q[3900]:+.1f}] over {m} gathers")
