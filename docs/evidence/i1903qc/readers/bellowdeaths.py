"""Deaths by a killing blow of The Hoardmonger's bellow, with and without an Insatiable Hunger cast finished in the 26 s before; all deaths by killing spell."""
import sys,collections as C;sys.path.insert(0,sys.argv[1]+'/readers')
from mj import load
for d in('no','po'):
    B=C.Counter();S=C.Counter();n=0
    for P in load(d):
        h=[e[0] for e in P['ev'] if e[3]=='enemy_cast' and e[4].get('spell')==1238801]
        for e in P['ev']:
            q=e[4]
            if e[3]=='died': n+=1
            if e[3]=='taken' and q.get('killed'):
                hung=any(0<e[0]-t<26 for t in h); S[q['spell'],'hunger' if hung else 'no hunger']+=1
                if q['spell'] in(1234681,1235125): B['hunger' if hung else 'no hunger']+=1
    print(d,'deaths',n,'bellow',dict(B)); print('  ',S.most_common(16))
