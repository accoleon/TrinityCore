"""make_stage.py OUT: nine parties of route 23351536 at +20 (ra to ri) and five of blood at +21 (rj to rn), all from the entrance; the party blocks are those of i1903tz's set.stage and blood-entrance.stage."""
import re,sys
R='/home/accoleon/wowmidnight/stacks/active/i1903tz/tree/docs/evidence/i1903tz-patrol/'
def blocks(f):
    L=open(R+f).read().split('\n'); prev=0
    for p in [i for i,l in enumerate(L) if l.startswith('party ')]:
        e=p+1
        while e<len(L) and L[e].startswith('  '): e+=1
        yield '\n'.join(L[prev:e]); prev=e
def named(b,new):
    n=re.findall(r'^bot (\S+)',b,re.M); assert len(n)==5,n
    cut=3 if all(x[-3:-1]=='tz' for x in n) else 2
    for x in n: b=re.sub(rf'\b{x}\b',x[:-cut]+new,b)
    return b
way=[b for b in blocks('set.stage') if 'keystone_route log-23351536' in b]; blood=list(blocks('blood-entrance.stage'))
assert way and blood
out=[named(way[i%len(way)],'r'+c) for i,c in enumerate('abcdefghi')]+[named(blood[i%len(blood)],'r'+c) for i,c in enumerate('jklmn')]
open(sys.argv[1],'w').write('\n\n'.join(out)+'\n')
