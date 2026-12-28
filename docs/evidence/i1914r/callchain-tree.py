import pickle,sys,collections
c=pickle.load(open(sys.argv[1],'rb'));T=sum(c.values())
m=sys.argv[2]
if m=='inc': # under root: inclusive list
    root=sys.argv[3];d=collections.Counter();R=0
    for st,n in c.items():
        if root=='-' : s=st
        elif root in st: s=st[:st.index(root)]
        else: continue
        R+=n
        for f in set(s): d[f]+=n
    print('root %.2f%%'%(100*R/T))
    for f,n in d.most_common(int(sys.argv[4]) if len(sys.argv)>4 else 60): print('%6.2f %s'%(100*n/T,f))
if m=='tree': # callees tree under root
    root=sys.argv[3];depth=int(sys.argv[4]);mn=float(sys.argv[5])
    t=lambda:[0,collections.defaultdict(t)]
    r=t()
    for st,n in c.items():
        if root not in st: continue
        i=st.index(root);r[0]+=n;x=r
        for f in reversed(st[max(0,i-depth):i]):
            x=x[1][f];x[0]+=n
    def p(x,name,d):
        print('  '*d+'%5.2f %s'%(100*x[0]/T,name))
        for k,v in sorted(x[1].items(),key=lambda z:-z[1][0]):
            if 100*v[0]/T>=mn:p(v,k,d+1)
    p(r,root,0)
if m=='callers':
    root=sys.argv[3];d=collections.Counter();k=int(sys.argv[4])
    for st,n in c.items():
        if root in st:
            i=st.index(root);d[' < '.join(st[i+1:i+1+k])]+=n
    for f,n in d.most_common(25): print('%6.2f %s'%(100*n/T,f))
if m=='self':
    root=sys.argv[3];d=collections.Counter()
    for st,n in c.items():
        if root=='-' or root in st: d[st[0]]+=n
    for f,n in d.most_common(int(sys.argv[4])): print('%6.2f %s'%(100*n/T,f))
