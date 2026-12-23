# creatures struck and share of the party's pack by area spell, per class of coverage; damage lost at coverage under a half and what a wait would cost
import sys; sys.path[:0]=['/tmp/nw/r']
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): from blade_avail import *
for s,ids in(('Rogue-Subtlety',{282449,280720,1269560}),('Rogue-Subtlety',{319175,319190,1269565}),('Warrior-Arms',{845,315961}),('Warrior-Arms',{446005})):
    for g,parties in(('logs',[X for r,X in D['ref'].items() if s in X and r!='27596246']),('ours',list(D['ours'].values()))):
        B=C.defaultdict(lambda:[0,0.]);n=0
        for X in parties:
            alld=sorted((x[0],x[4]) for p in X.values() for x in p['d'] if x[5] not in BOSS); T=[a[0] for a in alld]
            for t,e,w in series(X[s],ids,.6,1.4):
                if any(x[5] in BOSS for x in w): continue
                m=len({a[1] for a in alld[bisect.bisect_left(T,t-1):bisect.bisect_right(T,max(e,t+2)+1)]})
                if m<8: continue
                c=len({x[4] for x in w})/m; b='<.5' if c<.5 else '<.75' if c<.75 else 'full'
                B[b][0]+=1;B[b][1]+=sum(x[2] for x in w)/1e6;n+=1
        f=B['full'][1]/B['full'][0]
        print(s[:7],N.get(min(ids)),g,{k:(f'{100*v[0]/n:.0f}%','%.2f M each'%(v[1]/v[0])) for k,v in B.items()},'mean over full %.2f'%(sum(v[1] for v in B.values())/n/f))
