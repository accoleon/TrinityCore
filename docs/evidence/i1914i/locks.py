exec(open('hist.py').read().split("nm=[]")[0])
import re
hd=re.compile(r'^([0-9a-f]{16}) <(.*)>:$')
C=collections.Counter();name=None;prev=None;L=collections.Counter()
for l in open('ws.dis'):
    if l[0]=='0':
        m=hd.match(l)
        if m: name=m[2];prev=None
        continue
    i=l.find(':\t')
    if i<0: continue
    try:a=int(l[:i],16)
    except: continue
    o=l[i+2:].strip()
    if prev:
        k=H.get(a,0)
        if k: C[(name[:100],prev[:70])]+=k
        prev=None
    if o.startswith('lock ') or o.startswith('xchg '): prev=o
print('after-lock total',sum(C.values()),f'{100*sum(C.values())/tot:.2f}%')
for (n,p),k in C.most_common(60): print(f'{100*k/tot:.2f}% {k:4d} {n} | {p}')
