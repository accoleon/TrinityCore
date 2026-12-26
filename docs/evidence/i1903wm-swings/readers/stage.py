"""stage.py KIND ROUND OUT: fourteen parties of route log-22980036 at +21. KIND first: at the entrance (i1903wa's parties); snow: as the keys stood before the snow
field gather, one gather after The Hoardmonger died (i1903ur's four parties, repeated). The second snow round is the first one's file with other names: i1903ur's
stage file was gone by then."""
import re, sys
A='/home/accoleon/wowmidnight/stacks/active/'; kind,rnd,out=sys.argv[1:4]
def blocks(p):
    s=open(p).read(); i=s.index('\nbot ')+1; r=[]
    for m in re.finditer(r'^party .*\n(?:[ ]+.*\n?)+',s,re.M): r.append(s[i:m.end()].strip('\n')+'\n'); i=m.end()
    return r
if kind=='first': P=blocks(A+'i1903wa/tree/docs/evidence/i1903wa-plus21/set.stage')[:14]; tail=r'[a-n]$'
else: L=blocks(A+'i1903ur/tree/docs/evidence/i1903ur-snowfield/set.stage')[10:14]; P=[L[i%4] for i in range(14)]; tail=r'(ur|u)[a-n]$'
o=[]
for b,l in zip(P,'abcdefghijklmn'):
    for x in sorted({m[1] for m in re.finditer(r'^bot (\w+)',b,re.M)},key=len,reverse=True):
        y=re.sub(tail,'',x)+rnd+l; assert not re.search(r'(.)\1\1',y.lower()),y
        b=re.sub(rf'\b{x}\b',y,b)
    o.append(b)
open(out,'w').write(f'# {kind}: fourteen parties of route log-22980036 at +21 (readers/stage.py).\n\n'+'\n'.join(o))
