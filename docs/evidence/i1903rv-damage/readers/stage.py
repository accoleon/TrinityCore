import re
R='/home/accoleon/wowmidnight-runtime/evidence/'
def blocks(path):
    L=open(path).read().split('\n'); out=[]; start=0
    ends=[i for i,l in enumerate(L) if l.strip().startswith('keystone_route ')]
    for e in ends:
        j=e+1
        while j<len(L) and L[j].startswith('  '): j+=1
        out.append(L[start:j]); start=j
    return out
rm=blocks(R+'i1903rm-burst/set.stage'); rh=blocks(R+'i1903rh-plus21/set.stage')
pick=rh[:5]+rm[:3]+[rm[3],rm[4]]+rm[6:8]
out=[]
for n,b in enumerate(pick):
    suf='v'+'abcdefghijkl'[n]; t='\n'.join(b)
    names=re.search(r'^party (\S+)',t,re.M).group(1).split(','); old=names[0][-2:]
    assert all(x.endswith(old) for x in names),names
    for x in names: t=re.sub(r'\b%s\b'%re.escape(x),x[:-2]+suf,t)
    # the head of a set file names its own set
    t=re.sub(r'(?m)\A(#.*\n)+(?=#? ?.*)',lambda m:m.group(0),t)
    out.append(t); print(suf,[x[:-2]+suf for x in names],re.findall(r'keystone \d+ \d+|keystone_route \S+',t))
open('/home/accoleon/wowmidnight/stacks/active/i1903rv/tree/docs/evidence/i1903rv-damage/set.stage','w').write('# Twelve keys from the entrance: five of blood at +21, three of 23320902, two of 24460440 and two of 24953478 at +20.\n'+'\n'.join(out)+'\n')
