# report.py DIR(with sampler.bin,sampler.maps) BINARY [root regex] : self and inclusive share per function, inclusive under a root
import sys,struct,bisect,subprocess,re,collections
d,b=sys.argv[1:3]; root=re.compile(sys.argv[3]) if len(sys.argv)>3 else None; N=int(sys.argv[4]) if len(sys.argv)>4 else 60
maps=[]
for l in open(d+'/sampler.maps'):
    f=l.split(); a,e=[int(x,16) for x in f[0].split('-')]
    if 'x' in f[1]: maps.append((a,e,int(f[2],16),f[5] if len(f)>5 else '?'))
base=min(int(l.split('-')[0],16) for l in open(d+'/sampler.maps') if 'worldserver' in l)
et=subprocess.run(['readelf','-hW',b],capture_output=True,text=True).stdout
dyn='DYN' in et
syms=[]
for l in subprocess.run(['nm','-nC','--defined-only',b],capture_output=True,text=True).stdout.splitlines():
    p=l.split(' ',2)
    if len(p)==3 and p[1] in 'tTwWuU': syms.append((int(p[0],16),p[2]))
syms.sort(); addr=[s[0] for s in syms]
def short(n):
    n=re.sub(r'\[clone.*','',n); n=re.sub(r'\(anonymous namespace\)::','',n); i=n.find('(',1); return n[:i][:110] if i>0 else n[:110]
cache={}
def name(pc,leaf):
    q=pc if leaf else pc-1
    if q in cache: return cache[q]
    r='?'
    for a,e,o,f in maps:
        if a<=q<e:
            if 'worldserver' in f:
                k=bisect.bisect_right(addr,q-(base if dyn else 0))-1; r=short(syms[k][1])
            else: r='['+f.split('/')[-1]+']'
            break
    cache[q]=r; return r
data=open(d+'/sampler.bin','rb').read(); i=0; tot=0; selfc=collections.Counter(); inc=collections.Counter()
while i+16<=len(data):
    t,n=struct.unpack_from('<QQ',data,i); 
    if n>50: break
    pcs=struct.unpack_from('<%dQ'%n,data,i+16); i+=16+8*n
    names=[name(p,k==0) for k,p in enumerate(pcs)]
    if root:
        k=next((k for k,x in enumerate(names) if root.search(x)),None)
        if k is None: tot+=0; selfc['(outside)']+=1; continue
        names=names[:k+1]
    tot+=1; selfc[names[0]]+=1
    for x in set(names): inc[x]+=1
out=selfc.pop('(outside)',0)
print('samples',tot,'outside root',out)
print('-- inclusive'); [print('%6.2f%% %s'%(100*c/tot,n)) for n,c in inc.most_common(N)]
print('-- self'); [print('%6.2f%% %s'%(100*c/tot,n)) for n,c in selfc.most_common(N//2)]
