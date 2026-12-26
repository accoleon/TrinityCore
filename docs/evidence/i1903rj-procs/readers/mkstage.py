"""The stage of 14 parties: copies of one party block of each route under new names. mkstage.py IN OUT"""
import re,sys
L=open(sys.argv[1]).read()
parts=re.split(r'(?m)^(?=# stage-library from-report:)',L)[1:]
route=lambda b:re.search(r'keystone_route log-(\d+)',b).group(1)
src={}
for b in parts: src.setdefault(route(b),b)
out=['# Fourteen keys at +20 from the entrance: six of route 23320902, four of 24460440, four of 24953478. The parties of ../i1903ra-joins/set.stage under new names.\n']
seen=set()
i=0
for r,n in (('23320902',6),('24460440',4),('24953478',4)):
    b=src[r]; names=re.findall(r'(?m)^bot (\S+)',b); assert len(names)==5
    for k in range(n):
        suf='j'+chr(97+i); i+=1; t=b
        for m in sorted(names,key=len,reverse=True):
            new=m[:-2][:10]+suf; assert new not in seen,new; seen.add(new); assert len(new)<=12
            t=re.sub(r'\b'+m+r'\b',new,t)
        assert not any(re.search(r'\b'+m+r'\b',t) for m in names); out.append(t.rstrip('\n')+'\n\n')
open(sys.argv[2],'w').write('\n'.join(out))
print(len(seen),'bots',i,'parties')
