"""band.py WORKDIR : a caster's own spot moves at the bosses (dps_spot rows): how often, with which band, and the casts cancelled for them; beside it the yards the logs' casters
stand from the boss."""
import collections as C,json,math,statistics as S,sys
from drops import sampler
from table import R,O
for x in O: pass
A=C.defaultdict(C.Counter);M=C.Counter();CX=C.Counter()
for x in O:
    if x['spec']!='Elemental': continue
    k=x['run'],x['boss']; M[k]+=x['alive'][0][1]/60
    for t,kk,p,px,py in x['ev']:
        if '"dps_spot"' in p: d=json.loads(p); A[k][d['reason'],round(d.get('band_min') or 0,1),d.get('rule')]+=1
        if '"boss_band"' in p: CX[k]+=1
for k in A: print(k,round(M[k],1),'min',dict(A[k]),'casts cancelled',CX[k])
for side,L in(('log',R),('ours',O)):
    for b in('The Hoardmonger','Sentinel of Winter','Nalorakk'):
        D=[]
        for x in L:
            if x['boss']!=b or x['spec']!='Elemental': continue
            if side=='log':
                f=sampler(x['pos']); g=sampler([(a[0],a[2],a[1]) for a in x['bpos']]) if 0 else sampler(x['bpos']); lo,hi=x['alive'][0]
                for i in range(int(lo)+5,int(hi)-5):
                    p,q=f(i),g(i)
                    if p and q: D.append(math.dist(p,q))
            else: D+=[json.loads(e[2])['victim_yd'] for e in x['ev'] if '"arena_sample"' in e[2] and json.loads(e[2])['victim_yd']>0]
        if D: D.sort(); print(side,b,'Elemental yd from the boss: quartiles',[round(D[len(D)*q//4],1) for q in(1,2,3)],len(D))
