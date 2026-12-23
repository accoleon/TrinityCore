"""The Furies on the recorded and on the planned Echoes, through the real charge plan (charges.cpp.txt)."""
import runpy,sys,subprocess,collections,io,contextlib
A=sys.argv[1:] or ['14','7','2']; sys.argv=['replay.py']+A
G=runpy.run_path('replay.py')
W,P,T,living,Aset,hyp,OFF,S=[G[k] for k in ('W','P','T','living','A','hyp','OFF','S')]
for reach in (3.0,1.5):
  for loss in (0.08,0.2):
    for nm,f in Aset.items():
        inp=[]
        for w in W:
            if w['k']%2==0: continue
            pi=int(w['i'])-1; z=G['ours'][w['i']]['zul'][w['k']]; t=z[0]+OFF+2500
            inp.append(f"Z {w['key']} {w['zul'][0]} {w['zul'][1]} {reach}")
            for r in range(5):
                q=T[95+5*pi+r].at(t); inp.append(f"m {int(r==0)} 7 1 {loss if r==0 else 2.2*loss} {q[0]} {q[1]}")
            for p in living(f,w)+list(f(w).values()): inp.append(f'r {p[0]} {p[1]}')
            inp.append('.')
        o=subprocess.run([S+'i1903pk-charges'],input='\n'.join(inp)+'\n',capture_output=True,text=True).stdout.split('\n')[:-1]
        o=[l.split() for l in o]; n=sum(int(l[1]) for l in o)
        print(f'reach {reach} tank hit {loss:.0%} {nm:6s} Echoes {n} through {sum(int(l[2]) for l in o)} tank {sum(int(l[3]) for l in o)} others {sum(sum(map(int,l[4:8])) for l in o)} most on one other in a Fury {max(max(map(int,l[4:8])) for l in o)} walked by the others {sum(float(l[8]) for l in o)/len(o):.0f} yd a Fury, lowest health {min(float(l[9]) for l in o):.2f}')
