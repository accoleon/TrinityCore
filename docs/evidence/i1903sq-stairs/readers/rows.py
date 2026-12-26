"""rows.py PKL FROM TO [feature,...]: the rows of one key between two seconds of the stretch (from Sentinel of Winter's end)."""
import pickle,sys,json
d=pickle.load(open(sys.argv[1],'rb')); a=d['a']; lo,hi=float(sys.argv[2])+a,float(sys.argv[3])+a; fs=set(sys.argv[4].split(',')) if len(sys.argv)>4 else None
R=[(t,m,f,y,p) for t,m,f,y,p in d['rows']]+[(t,'-',f,y,p) for t,f,y,p in d['inst_rows']]
R.sort(key=lambda r:r[0]); last=None;n=0
for t,m,f,y,p in R:
    if lo<=t<=hi and (not fs or f in fs or f+'.'+y in fs) and not (fs is None and f in('metrics','perf','steer','rotation','heal')):
        s=f"{m[:5]:5s} {f}.{y} "+' '.join(f"{k}={v}" for k,v in p.items() if v not in (None,'',[]))[:330]
        if s!=last: print(f"{t-a:6.1f} {s}")
        last=s
