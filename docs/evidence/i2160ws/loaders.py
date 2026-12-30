"""loaders.py <dir> <boots> <min ms>: median time from each loader's first line to the next loader's, before and after, over the boots"""
import re,sys
from statistics import median
from collections import defaultdict
d,n,m=sys.argv[1],int(sys.argv[2]),float(sys.argv[3])
def boot(p):
    rows=[]
    for l in open(p,errors='replace'):
        x=re.match(r'\S+T(\d+):(\d+):([\d.]+)Z (.*)',l)
        if x: rows.append((int(x[1])*3600+int(x[2])*60+float(x[3]),x[4]))
        if x and 'World initialized' in x[4]: break
    r=defaultdict(float); cur='start to first loader line'; t0=t=rows[0][0]
    for ts,s in rows:
        if re.match(r'(Loading|Initiali[zs]|Indexing|Validating|Computing|Starting|Calculate|Updating|Opening|Connect|Enabl|Delet|Return|Check)',s):
            r[cur]+=(ts-t)*1000; cur,t=s[:70],ts
    r[cur]+=(rows[-1][0]-t)*1000; r['TOTAL first line to World initialized']=(rows[-1][0]-t0)*1000
    return r
B=[boot(f'{d}/before{i}.log') for i in range(1,n+1)]; A=[boot(f'{d}/after{i}.log') for i in range(1,n+1)]
keys=set().union(*B,*A); t=[(median(x.get(k,0) for x in B),median(x.get(k,0) for x in A),k) for k in keys]
print('| loader | before ms | after ms |\n|---|---:|---:|')
o=[0,0,0]
for b,a,k in sorted(t,reverse=True):
    if max(b,a)>=m: print(f'| {k} | {b:.0f} | {a:.0f} |')
    else: o[0]+=b;o[1]+=a;o[2]+=1
print(f'| {o[2]} others below {m:.0f} ms | {o[0]:.0f} | {o[1]:.0f} |')
