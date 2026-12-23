import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
# whole trash: per hits; EQ casts per builder
s='Shaman-Elemental'
def batches(p,ids,lo,hi):
    ws={int(w[1]//5) for w in wins(p,lo,hi,L,1)}
    b=C.Counter();h=C.Counter();seen=set()
    for x in p['d']:
        if int(x[0]//5) in ws and x[1] in ids and not x[7]:
            h[x[1]]+=1
            k=(x[1],round(x[0]*5))
            if k not in seen and (x[1],k[1]-1) not in seen: seen.add(k);b[x[1]]+=1
    c=C.Counter()
    last={}
    for t,x in p['c']:
        if int(t//5) in ws and t-last.get(x,-9)>.4: c[x]+=1; last[x]=t
    return len(ws),b,h,c
for lo,hi in((8,30),(5,7),(1,4)):
  for g,src in(('ref',[D['ref']['26968381'][s]]),('ours',[X[s] for X in D['ours'].values()])):
    n=0;B=C.Counter();H=C.Counter();K=C.Counter()
    for p in src:
        a,b,h,c=batches(p,{188443,285452,1259101,45297,285466,188389,77478},lo,hi);n+=a;B+=b;H+=h;K+=c
    print(lo,hi,g,n,{(N.get(k),k):(round(B[k]*12/n,1),round(H[k]*12/n,1)) for k in B},{(N.get(k),k):round(K[k]*12/n,1) for k in K if K[k]*12/n>.5})
