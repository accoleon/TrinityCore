"""newmob.py logs|SET...: every creature first struck by or striking the tank in the ridge's window: the farthest other member's distance to the healer and to the tank at that moment."""
import sys,math
from held import *
for a in sys.argv[1:]:
    Y=[];Z=[];far=[];nf=0
    for lab,S,H,F in sets(a):
        nf+=1;ks={g:[x[0] for x in S['pos'].get(g,[])] for g in S['members']};q=lambda g,t:at(S['pos'].get(g,[]),ks[g],t);T,he=S['tank'],S['healer'];first={};ent={}
        for r in S['dealt']:
            if r[1]==T and r[3] not in(PRISON,0): first[r[2]]=min(first.get(r[2],1e9),r[0]);ent[r[2]]=r[3]
        for u,t in first.items():
            if not S['from']+3<=t<=S['to']: continue
            pt,ph=q(T,t),q(he,t)
            if not pt or not ph: continue
            v=[(math.dist(p[:2],ph[:2]),math.dist(p[:2],pt[:2]),S['members'][g][1]) for g in S['members'] if g not in(T,he) and (p:=q(g,t)) and p[2]>0]
            if not v: continue
            Y.append(max(x[0] for x in v));Z.append(math.dist(pt[:2],ph[:2]))
            if Y[-1]>40: far.append((lab,round(t,1),str((S['unit'].get(u) or (0,'?'))[1]),[(round(x[0]),round(x[1]),x[2]) for x in v if x[0]>40]))
    s=sorted(Y);print('==',a,'fights',nf,'creatures',len(Y),'farthest member to healer p50/90/99/max',[round(s[int(p*(len(s)-1))]) for p in(.5,.9,.99,1)],'over 40:',len(far),'in fights',len({x[0] for x in far}))
    for x in far[:10]: print('  ',*x)
