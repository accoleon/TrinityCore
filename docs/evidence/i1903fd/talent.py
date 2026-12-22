"""Reads a talent import string: which TraitDefinition spells of a class tree it takes. talent.py <string> <spell>..."""
import subprocess,sys,re
W='/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
A='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/'
def find(t,**k):
    o=subprocess.run([W,'find',t,'--where',*[f'{a}={b}' for a,b in k.items()],'--limit','5000'],capture_output=True,text=True).stdout.splitlines()
    return [dict(re.findall(r'(\w+)=(\S+)',l),_id=l.split()[0]) for l in o if '=' in l]
def main(s,spells):
    bits=[A.index(c)>>i&1 for c in s for i in range(6)]; p=0
    def rd(n):
        nonlocal p
        v=sum(b<<i for i,b in enumerate(bits[p:p+n])); p+=n; return v
    ver,spec=rd(8),rd(16); rd(128); print('version',ver,'spec',spec)
    want={}
    for sp in spells:
        for d in find('TraitDefinition',SpellID=sp):
            for e in find('TraitNodeEntry',TraitDefinitionID=d['_id']):
                for x in find('TraitNodeXTraitNodeEntry',TraitNodeEntryID=e['_id']): want[int(x['TraitNodeID'])]=(sp,x)
    print('nodes',want)
    trees={find('TraitNode',ID=n)[0]['TraitTreeID'] for n in want}
    nodes=sorted(int(x['_id']) for t in trees for x in find('TraitNode',TraitTreeID=t)); print('tree',trees,len(nodes))
    for n in nodes:
        sel=rd(1); bought=rank=ch=None
        if sel:
            bought=rd(1)
            if bought:
                if rd(1): rank=rd(6)
                if rd(1): ch=rd(2)
        if n in want: print(want[n][0],'node',n,'taken' if sel else 'NOT taken','bought',bought,'rank',rank,'choice',ch,want[n][1])
    print('bits left',len(bits)-p,sum(bits[p:]))
main(sys.argv[1],sys.argv[2:])
