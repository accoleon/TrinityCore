"""leave.py WORKDIR : the melee bearer of Echoing Maul: yards left to its drop at 4, 3.5 .. 0 s before it lands, and its idle share of each half second."""
import pickle,sys,math,collections as C,statistics as S
from pathlib import Path
from drops import sampler
from table import idle
R,O=pickle.load(open(Path(sys.argv[1])/'bosses.pkl','rb'))
for side,L in(('log',R),('ours',O)):
    Y=C.defaultdict(list);I=C.defaultdict(list)
    for x in L:
        if x['boss']!='Nalorakk' or x['spec'] not in('Arms','Feral','Outlaw','Subtlety'): continue
        if side=='ours' and x['spec']=='Subtlety': continue
        f=sampler(x['pos']); g=idle(x['casts'],x['alive']); last=-99
        for e in x['taken']:
            if e[2]!=1242887 or e[0]-last<6: continue
            last=t=e[0]; q=f(t)
            if not q or t+4>x['alive'][0][1]: continue
            for k in range(-10,11):
                p=f(t+k/2)
                if p: Y[k].append(math.dist(p,q))
                I[k].append(sum(max(0,min(b,t+k/2+.5)-max(a,t+k/2)) for a,b in g)/.5)
    print(side,len(I[0]),'drops; s before/after: yards to the drop spot (median) / idle %'); print('  '+' '.join(f"{k/2:+.1f}:{S.median(Y[k]):.0f}/{100*S.mean(I[k]):.0f}" for k in range(-10,11)))
