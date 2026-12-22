"""fury_cases.py WORKDIR > cases.txt : every Fury of the War God of the stored parties as a case for fury_replay.cpp: Zul'jarra, the boss (fitted from the members'
logged distances to it), the Echoes in the order they were sent with their times (server log), the members where they stood as it began."""
import bisect,collections as C,json,math,re,statistics as S,sys
from pathlib import Path
from drops import sampler
from table import O
W=Path(sys.argv[1]); ROLE={'Blood':'T','Brewmaster':'T','Holy':'H','Restoration':'H','Elemental':'R'}
n=0
for d,run in(('corr1','lc4'),('corr2','lc7')):
    L=open(W/'sl'/d/'Server.log',errors='replace').read().split('\n'); X=[x for x in O if x['run']==run and x['boss']=='Nalorakk']
    fl=[int(m[1]) for l in L for m in[re.search(r'\[(\d+)\].*Echoing Fury 1243408 on',l)] if m]
    fe=sorted(x['t0']+1000*e[0] for x in X for e in x['taken'] if e[2]==1243408)
    # the offset of the two clocks: the one that puts most hits within 60 ms of a log line
    c=C.Counter(round((b-a)/50) for a in fl for b in fe); off=50*c.most_common(1)[0][0]
    print(d,'offset',off,c.most_common(2),file=sys.stderr)
    F=[];cur={}
    for l in L:
        m=re.search(r'\[(\d+)\] i(\d+) Nalorakk: Fury of the War God 1243002 at 100 energy, .* at \((-?[\d.]+), (-?[\d.]+)\)',l)
        if m: cur[m[2]]=dict(t=int(m[1]),zx=float(m[3]),zy=float(m[4]),e=[],inst=m[2]); F.append(cur[m[2]]); continue
        m=re.search(r"\[(\d+)\] i(\d+) Nalorakk: Echo of Nalorakk \S+ activated \d+ of (\d+) .* from \((-?[\d.]+), (-?[\d.]+)\)",l)
        if m and m[2] in cur: cur[m[2]]['e'].append(((int(m[1])-cur[m[2]]['t'])/1000,float(m[4]),float(m[5]))); cur[m[2]]['n']=int(m[3])
    for f in F:
        if len(f['e'])<4 or len(f['e'])!=f.get('n'): continue
        T=f['t']+off; P=[x for x in X if x['t0']<=T<=x['t0']+1000*x['hi']]
        by=C.defaultdict(list)
        for x in P: by[x['enc']].append(x)
        best=None
        for enc,v in by.items():
            # the pull whose tank stands by Zul'jarra
            tk=[x for x in v if ROLE.get(x['spec'])=='T'][:1]
            if not tk: continue
            p=sampler(tk[0]['pos'])((T+2500-tk[0]['t0'])/1000)
            if p:
                dz=math.hypot(p[0]-f['zx'],p[1]-f['zy'])
                hits=sum(1 for x in v for e in x['taken'] if e[2]==1243408 and T+3500<=x['t0']+1000*e[0]<=T+1000*(f['e'][-1][0]+5)); near=sum(1 for l in ())
                if best is None or dz<best[0]: best=(dz,v,hits)
        if not best or best[0]>6: continue
        v=best[1]; D=[]
        for x in v:
            a=(T-x['t0'])/1000
            for t,k,p,px,py in x['ev']:
                if a+.5<=t<=a+f['e'][-1][0] and px is not None:
                    q=json.loads(p) if p[:1]=='{' else {}
                    r=q.get('victim_yd') if k=='spacing.posture' else q.get('distance') if k=='rotation.cast' and q.get('gate')=='out_of_range' and q.get('target')=='Nalorakk' else None
                    if r and r>0: D.append((px,py,r))
        if len(D)<4: continue
        # centre distances: arena_sample's is centre to centre as out_of_range's
        fx=min(((sum(min(abs(math.hypot(px-bx,py-by)-r),4) for px,py,r in D)/len(D),bx,by) for bx in [f['zx']+i*.75 for i in range(-34,35)] for by in [f['zy']+j*.75 for j in range(-34,35)]))
        if fx[0]>1.2: continue
        n+=1; print('F',d,f['inst'],round(T),f['zx'],f['zy'],round(fx[1],1),round(fx[2],1),round(fx[0],2),len(f['e']),len(v))
        for e in f['e']: print('E',*e)
        for x in v:
            p=sampler(x['pos'])((T-x['t0'])/1000)
            a=(T-x['t0'])/1000
            h=sum(1 for e in x['taken'] if e[2]==1243408 and a+3.5<=e[0]<=a+f['e'][-1][0]+5)
            if not p: p=(f['zx'],f['zy'])
            print('M',x['spec'],ROLE.get(x['spec'],'M'),round(p[0],1),round(p[1],1),h)
print(n,'cases',file=sys.stderr)
