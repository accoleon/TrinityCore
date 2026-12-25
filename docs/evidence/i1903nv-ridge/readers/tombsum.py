# the prisons of members Pulverize hit while rooted: health at the cast's begin (-4 s) and at the hit, how many stood together, and the party's damage in the 8 s before by target. usage: tombsum.py < freed.txt
import sys,re,ast,statistics as S,collections as C
A=[];B=[];N=[];T=C.Counter()
for l in sys.stdin:
    m=re.search(r"tomb hp (\[.*?\]) others last seen (\[.*?\]) \| dmg k (\{.*?\})",l)
    if not m: continue
    s=ast.literal_eval(m[1]); a=[h for t,h in s if t<=-3.3]; b=[h for t,h in s if t<=.6]
    if a: A.append(a[-1])
    if b: B.append(b[-1])
    N.append(1+len(ast.literal_eval(m[2])))
    for k,v in ast.literal_eval(m[3]).items(): T[k.split('>')[1]]+=v
print('prisons',len(N),'health % 4 s before',S.median(A),'at the hit',S.median(B),'standing together',C.Counter(N),'damage share',{k:round(v/sum(T.values()),2) for k,v in T.items()})
