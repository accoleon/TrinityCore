# usage: hp.py heapfile binary [regex-of-owner] : scaled live bytes per stack, inclusive by function
import sys,re,math,bisect,subprocess,collections
hf,binf=sys.argv[1:3]; focus=sys.argv[3] if len(sys.argv)>3 else None
lines=open(hf).read().split('\n'); R=int(lines[0].split('/')[1])
base=None
for l in lines:
    m=re.match(r'^([0-9a-f]+)-([0-9a-f]+) (\S+) ([0-9a-f]+) .*worldserver',l)
    if m: base=int(m[1],16)-int(m[4],16); break
sy=[]
for l in subprocess.run(['nm','-C','--defined-only',binf],capture_output=True,text=True).stdout.split('\n'):
    p=l.split(' ',2)
    if len(p)==3 and p[1] in 'tTwWuV': sy.append((int(p[0],16),p[2]))
sy.sort(); ad=[a for a,_ in sy]
def name(a):
    a-=base+1
    if a<0 or a>ad[-1]+1000000: return '?lib'
    return sy[bisect.bisect_right(ad,a)-1][1]
st=[];cur=None
for l in lines[1:]:
    if l.startswith('@'): cur=[int(x,16) for x in l[1:].split()]
    elif l.startswith('  t*:') and cur:
        c,b=map(int,re.findall(r'(\d+): (\d+)',l)[0]); 
        if c:
            avg=b/c; s=1/(1-math.exp(-avg/R)); st.append((b*s,c*s,[name(x) for x in cur])); 
        cur=None
tot=sum(s[0] for s in st)
print('base',hex(base),'total MB',tot/1048576)
def short(n): return re.sub(r'<.*','<>',re.sub(r'\(.*','',n)) if not n.startswith('std::') else n[:110]
if not focus:
    inc=collections.Counter()
    for b,c,n in st:
        for f in set(n): inc[f]+=b
    for f,b in inc.most_common(170): print('%8.1f  %s'%(b/1048576,f[:170]))
else:
    agg=collections.defaultdict(lambda:[0,0])
    depth=int(sys.argv[4]) if len(sys.argv)>4 else 6
    for b,c,n in st:
        k=next((i for i,f in enumerate(n) if re.search(focus,f)),None)
        if k is None: continue
        fr=[f for f in n[:k+1] if not re.search(r'^(je_|prof_|_Unwind|operator new|malloc|imalloc|calloc)',f)][-depth:]
        a=agg[' < '.join(x[:130] for x in fr)]; a[0]+=b;a[1]+=c
    print('focus MB',sum(a[0] for a in agg.values())/1048576)
    for k,a in sorted(agg.items(),key=lambda x:-x[1][0])[:int(sys.argv[5]) if len(sys.argv)>5 else 30]: print('%8.1f MB %9d n %6.0f avg  %s'%(a[0]/1048576,a[1],a[0]/a[1],k))
