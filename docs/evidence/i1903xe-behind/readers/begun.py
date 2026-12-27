"""begun.py SET...: the tank's orders that begin a pull or lead the pack on (pull/pull 'pulling', pull/chain 'target', 'draw', 'regroup') from the ridge's begin to Sentinel of Winter's, with a member other than the
tank held in a prison at that moment, or over 40 yd from the healer. Held ones apart: over 30 yd from the tank or over 40 yd from the healer. -v prints each."""
import sys,pickle,math,collections as C
from held import *
V='-v' in sys.argv;KIND={('pull','pulling'):'pull',('chain','target'):'leg',('chain','draw'):'draw',('chain','regroup'):'to stand'}
for a in [x for x in sys.argv[1:] if x!='-v']:
    tot=C.Counter();by=C.Counter();out=[];nf=0
    for lab,S,H,F in sets(a):
        nf+=1;ks={g:[x[0] for x in S['pos'].get(g,[])] for g in S['members']};q=lambda g,t:at(S['pos'].get(g,[]),ks[g],t);T,he=S['tank'],S['healer']
        dead=C.defaultdict(list)
        for t,g in S['dead']: dead[g].append(t)
        for x in S['ev']:
            k=KIND.get((x[3],x[4].get('result'))) if x[2]=='pull' else None
            if not k or x[1]!=T or not S['from']-1<=x[0]<=S['to']: continue
            t=x[0];tot[k]+=1;pt,ph=q(T,t),q(he,t)
            if not pt or not ph: continue
            h=[];f=[]
            for g in S['members']:
                p=q(g,t)
                if g==T or not p or p[2]<=0 or any(d<=t for d in dead[g]): continue
                yt,yh=math.dist(p[:2],pt[:2]),math.dist(p[:2],ph[:2])
                if any(u<=t-.1 and t<v-.1 for u,v in H.get(g,[])): h.append((S['members'][g][1],round(yt),round(yh)))
                elif g!=he and yh>40: f.append((S['members'][g][1],round(yt),round(yh)))
            if h: by[k,'held']+=1
            if any(y>30 or z>40 for _,y,z in h): by[k,'held apart']+=1
            if f: by[k,'beyond healer']+=1
            if any(y>30 or z>40 for _,y,z in h) or f: out.append((lab,round(t,1),k,x[4].get('name') or '','held',h,'beyond the healer',f))
    print('=====',a,'fights',nf,'orders',dict(tot),'|',{' '.join(k):v for k,v in sorted(by.items())})
    if V:
        for o in out: print('  ',*o)
