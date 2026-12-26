import re,sys
S='/home/accoleon/wowmidnight/stacks/active/'
def party(f,route):
    t=open(f).read(); b=re.split(r'(?m)^(?=# stage-library from-report)',t)
    x=[p for p in b[1:] if 'keystone_route log-'+route in p]
    q=x[0]; i=q.index('keystone_route log-'+route); j=q.find('\n\n',i)
    return b[0],q[:j] if j>0 else q
src=[('/home/accoleon/wowmidnight-runtime/evidence/i1903ra-joins/wave/set.stage','24953478',6),
     ('/home/accoleon/wowmidnight-runtime/evidence/i1903ra-joins/wave/set.stage','24460440',3),
     (S+'i1903ri/tree/docs/evidence/i1903rc-reach/set.stage','23320902',3)]
out=[];n=0
for f,r,c in src:
    head,p=party(f,r)
    if not out: out.append(head)
    names=re.findall(r'(?m)^bot (\S+)',p); assert len(names)==5
    p,k=re.subn(r'keystone 586 \d+','keystone 586 21',p); assert k==1
    for _ in range(c):
        q=p
        for name in names:
            new=name[:-2]+'z'+chr(97+n) if len(name)>=11 else name[:9]+'z'+chr(97+n)
            assert len(new)<=12,new
            q=re.sub(r'\b'+name+r'\b',new,q)
        out.append(q.rstrip()+'\n\n'); n+=1
open(S+'i1903ri/tree/docs/evidence/i1903ri-ready/set.stage','w').write(''.join(out))
