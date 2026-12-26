"""make_stage.py OUT: nine parties of route 23351536 and three of 24460440 at +20, two of blood at +21, all from the entrance, new names. The party blocks are those
of i1903tp's and i1903tg's set.stage."""
import re,sys
R='/home/accoleon/wowmidnight/stacks/active/'
tp=open(R+'i1903tp/tree/docs/evidence/i1903tp-calls/set.stage').read(); tg=open(R+'i1903tg/tree/docs/evidence/i1903tg-route24460440/set.stage').read()
def block(text,first,old,new):
    """the block of the party that holds the bot FIRST+old: from the end of the party before to its own last indented line"""
    L=text.split('\n'); p=next(i for i,l in enumerate(L) if l.startswith('party ') and re.search(rf'\b{first}{old}\b',l))
    prev=max([i for i in range(p) if L[i].startswith('party ')],default=-1); a=prev+1
    while prev>=0 and L[a].startswith('  '): a+=1
    e=p+1
    while e<len(L) and L[e].startswith('  '): e+=1
    b='\n'.join(L[a:e]); names=re.findall(r'^bot (\S+)',b,re.M); assert len(names)==5,names
    for n in names:
        assert n.endswith(old),n; b=re.sub(rf'\b{n}\b',n[:-len(old)]+new,b)
    return b
out=[block(tp,'Thianum','pa','z'+c) for c in 'abcdefghi']+[block(tg,'Keinu','ta','z'+c) for c in 'jkl']+[block(tp,'Morvik','tph','tz'+c) for c in 'mn']
open(sys.argv[1],'w').write('\n\n'.join(out)+'\n')
