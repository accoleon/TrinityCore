import sys
def rd(p):
    r=[l.rstrip('\n').split('\t') for l in open(p)]; d={}
    for a,b in zip(r,r[1:]): d[a[8]]=d.get(a[8],0)+(int(b[1])-int(a[1]))/1024
    e=[x for x in r if x[8]=='END'][0]; p=[x for x in r if x[8]=='after purge'][0]
    return d,[int(v)//1024 for v in e[1:8]],[int(v)//1024 for v in p[1:8]]
fs=[rd(p) for p in sys.argv[1:]]
for k in sorted(fs[0][0],key=lambda k:-fs[0][0][k])[:30]: print('%-45s'%k,*['%8.1f'%f[0].get(k,0) for f in fs])
print('%-45s'%'other steps',*['%8.1f'%(sum(f[0].values())-sum(f[0].get(k,0) for k in sorted(fs[0][0],key=lambda k:-fs[0][0][k])[:30])) for f in fs])
print('END allocated active metadata resident retained RssAnon HWM'); 
for f in fs: print(f[1],'after purge',f[2])
