import re,sys,collections
sys.argv=[sys.argv[0]]+sys.argv[1:]
exec(open('hist.py').read().split("nm=[]")[0])
pats=[re.compile(p) for p in sys.argv[1:]]
res=[collections.Counter() for _ in pats]
hd=re.compile(r'^([0-9a-f]{16}) <(.*)>:$')
name=None;ins=[]
def flush():
    if not ins: return
    calls=[i for i,(a,o) in enumerate(ins) if 'call ' in o or ('jmp ' in o and '<' in o and '+0x' not in o)]
    hit=[i for i in calls if any(p.search(ins[i][1]) for p in pats)]
    if not hit: return
    tg=set()
    for a,o in ins:
        if o[0]=='j':
            m=re.search(r'\s([0-9a-f]+)',o)
            if m: tg.add(int(m[1],16))
    # block bounds
    b=0;blk=[0]*len(ins)
    for i,(a,o) in enumerate(ins):
        if a in tg: b+=1
        blk[i]=b
        if o[0]=='j' or o[:3]=='ret': b+=1
    n=collections.Counter();s=collections.Counter()
    for i,(a,o) in enumerate(ins): n[blk[i]]+=1;s[blk[i]]+=H.get(a,0)
    for i in hit:
        for k,p in enumerate(pats):
            if p.search(ins[i][1]): res[k][name]+= (s[blk[i]]+0.0)/n[blk[i]]
for l in open('ws.dis'):
    if l[0]=='0':
        m=hd.match(l)
        if m: flush();name=m[2];ins=[]
        continue
    i=l.find(':\t')
    if i>0: ins.append((int(l[:i],16),l[i+2:].strip()))
flush()
for p,c in zip(pats,res):
    T=sum(c.values()) or 1
    print('==',p.pattern,round(T,2))
    for n,v in c.most_common(18): print(f'  {100*v/T:5.1f}% {n[:130]}')
