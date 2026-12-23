"""Recorded Echoing Mauls planned again by BotDropPlan (replay.cpp.txt), before and after. args: circle yd, lane half yd, keep weight"""
from lib import *
import subprocess, statistics as st, random
S='/home/accoleon/wowmidnight-runtime/scratch/'
import sys
circle=sys.argv[1] if len(sys.argv)>1 else '14'
lane=sys.argv[2] if len(sys.argv)>2 else '7'; kw=float(sys.argv[3]) if len(sys.argv)>3 else 2.0
show='show' in sys.argv
D=load(); T={g:Track(v) for g,v in D['track'].items()}; ours=json.load(open(S+'i1903pk-echoes.json')); FL={tuple(c) for c in json.load(open(S+'i1903pk-floor.json'))}
OFF=1797990581330; STEP=2; X0,Y0,N=4950,-4892,42
rows=[f'F {N} {X0} {Y0} {STEP}']+[''.join('1' if (X0+i*STEP,Y0+j*STEP) in FL else '0' for i in range(N)) for j in range(N)]
cells=[(X0+i*STEP,Y0+j*STEP) for j in range(N) for i in range(N) if (X0+i*STEP,Y0+j*STEP) in FL]
first={}
for t,g,ty,d,x,y in D['hazard']:
    if d['what']=='carried' and d.get('spell_id')==1242869: first.setdefault((g,round((t-OFF)/6000)),d['max_travel_yd'])
inp=list(rows); W=[]
NAME={'Kedrel':0,'Braev':1,'Gelvein':2,'Gouglor':3,'Tethou':4}
def gid(n,pi): return 95+5*pi+NAME[n[:-2]]
for i,p in sorted(ours.items()):
    if not p['mauls']: continue
    pi=int(i)-1; inp.append('P '+i); nxt=(5009.,-4846.5)
    for k,m in enumerate(p['mauls']):
        t=m['t']+OFF; lp=p['zul'][k]; tk=T[95+5*pi].at(lp[0]+OFF); b=math.atan2(lp[3]-tk[1],lp[2]-tk[0]); boss=(tk[0]-6*math.cos(b),tk[1]-6*math.sin(b))
        cur=nxt; nxt=boss
        if k and k%2==0: inp.append('D 6')
        inp.append(f'M {i}/{k} {boss[0]} {boss[1]} {b} 2 {cur[0]} {cur[1]} 10.9 {kw} {boss[0]} {boss[1]} 10.9 {kw}')
        mk=[n for n,x,y in m['marks']]; tank=T[95+5*pi].at(t); heal=T[96+5*pi].at(t); rec={}
        for n,x,y in m['marks']:
            g=gid(n,pi); a=tank if role(g)=='healer' else heal
            sp=min((abs(q[0][1]-round((t-OFF)/6000)),q[1]) for q in first.items() if q[0][0]==g)[1]
            inp.append(f'b {n} {x} {y} {max(sp-2,5)} {a[0]} {a[1]} 37')
        for r in range(5):
            g=95+5*pi+r
            if not any(gid(n,pi)==g for n in mk):
                q=T[g].at(t+3900); inp.append(f'm {q[0]} {q[1]}')
        inp.append('.')
        drops={d[1]:(d[2],d[3]) for d in p['drops'] if 0<d[0]-m['t']<6000}
        W.append(dict(key=f'{i}/{k}',i=i,k=k,cur=cur,boss=boss,b=b,zul=(lp[2],lp[3]),marks={n:(x,y) for n,x,y in m['marks']},drops=drops))
r=subprocess.run([S+'i1903pk-replay',circle,lane],input='\n'.join(inp)+'\n',capture_output=True,text=True)
P=collections.defaultdict(dict); miss=0
for l in r.stdout.splitlines():
    if l[0]=='P': continue
    k,n,f,x,y,w=l.split()
    if f=='1': P[k][n]=(float(x),float(y))
    else: miss+=1
def living(which,w):
    c=w['k']//2; return [p for v in W if v['i']==w['i'] and 2*(c-1)<=v['k']<w['k'] for p in which(v).values()]
A={'before':lambda v:v['drops'],'after':lambda v:P[v['key']]}
random.seed(1)
print('circle',circle,'lane',lane,'keep',kw,'| bearers without a spot',miss,'|',r.stderr.strip())
for nm,f in A.items():
    free=collections.defaultdict(list);ring=[];rn=[];walk=[];pair=[];stand=[];cross=0;lz=[];spread=[];stops=[];gap=[]
    for w in W:
        L=living(f,w); N_=list(f(w).values()); allp=L+N_
        free[w['k']].append(sum(all(hyp(c,p)>8 for p in allp) for c in cells)/len(cells))
        rg=[c for c in cells if 3<=hyp(c,w['boss'])<=10.9]; ring.append(sum(all(hyp(c,p)>8 for p in allp) for c in rg)/len(rg)); rn.append(sum(hyp(p,w['boss'])<18.9 for p in allp))
        for n,p in f(w).items():
            walk.append(hyp(p,w['marks'][n])); 
            if L: stand.append(min(hyp(p,q) for q in L))
            s=w['marks'][n]
            for q in L:
                dx,dy=p[0]-s[0],p[1]-s[1]; z=dx*dx+dy*dy; u=max(0,min(1,((q[0]-s[0])*dx+(q[1]-s[1])*dy)/z)) if z else 0
                cross+=hyp((s[0]+u*dx,s[1]+u*dy),q)<=3.25
        pair+=[min(hyp(a,b) for b in N_ if b is not a) for a in N_ if len(N_)>1]
        # the cover's ground: from the boss 24 yd past the tank; the nearest Echo to its line
        e=[(p,(p[0]-w['boss'][0])*math.cos(w['b'])+(p[1]-w['boss'][1])*math.sin(w['b']),abs((p[1]-w['boss'][1])*math.cos(w['b'])-(p[0]-w['boss'][0])*math.sin(w['b']))) for p in allp]
        lz.append(sum(0<=al<=24 and ac<4.5 for p,al,ac in e))
        if w['k']%2==1:
            z=w['zul']; B=[math.atan2(p[1]-z[1],p[0]-z[0]) for p in allp]; mean=math.atan2(sum(map(math.sin,B)),sum(map(math.cos,B)))
            spread.append(math.degrees(max(abs(math.remainder(x-mean,2*math.pi)) for x in B))*2)
            best=0
            for rad in (1,2,3,4.5):
                for a in range(24):
                    s=(z[0]+rad*math.cos(a*math.pi/12),z[1]+rad*math.sin(a*math.pi/12)); c=0
                    for p in allp:
                        L_=hyp(p,z); al=((s[0]-p[0])*(z[0]-p[0])+(s[1]-p[1])*(z[1]-p[1]))/L_; ac=abs((s[0]-p[0])*(z[1]-p[1])-(s[1]-p[1])*(z[0]-p[0]))/L_
                        c+= ac<=2.5 and al-math.sqrt(3.5**2-ac*ac)<=L_-4
                    best=max(best,c/len(allp))
            stops.append(best)
            ar=sorted(i+hyp(p,z)/14 for i,p in enumerate(allp)); gap.append(min(b-a for a,b in zip(ar,ar[1:])))
    hits=0
    for _ in range(200):
        for w in W:
            q=[(p[0]+.5*math.cos(a),p[1]+.5*math.sin(a)) for p in f(w).values() for a in [random.random()*6.283]]
            hits+=sum(hyp(a,b)<=8 for a in q for b in q if a is not b)+sum(hyp(a,b)<=8 for a in q for b in living(f,w))
    print('%-6s free floor %% by wave %s | boss ring free %.0f%%, Echoes within reach of it %.1f | walk med %.1f sum a party %.0f | pair min %.1f med %.1f | standing min %.1f med %.1f | walks through an Echo %d | Echoes in the cover lane %d | Fury: widest angle med %.0f, one stand stops %.0f%% (worst %.0f%%), least gap %.2f s | bearers struck, 0.5 yd off at random, a fight %.2f'%(nm,' '.join('%.0f'%(100*st.mean(v)) for k,v in sorted(free.items())),100*st.mean(ring),st.mean(rn),st.median(walk),sum(walk)/4,min(pair),st.median(pair),min(stand),st.median(stand),cross,sum(lz),st.median(spread),100*st.mean(stops),100*min(stops),st.median(gap),hits/200/4))
if show:
    for w in W: print(w['key'],'boss',[round(q) for q in w['boss']],{n[:3]:(tuple(round(q) for q in w['marks'][n]),tuple(round(q) for q in w['drops'][n]),tuple(round(q) for q in P[w['key']].get(n,(0,0)))) for n in w['marks']})
print('walk yd a party by role, before | after:',{r:'%.0f | %.0f'%tuple(sum(hyp(f(w)[n],w['marks'][n]) for w in W for n in f(w) if role(gid(n,int(w['i'])-1))==r)/4 for f in A.values()) for r in ROLE[1:]})
