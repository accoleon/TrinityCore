"""When wind struck members in a log, and where the tank walked: wind.py RUN FROM TO"""
from split import *
import sys,collections
for run,a,b in (('23351536',560,760),('23320902',530,720),('24953478',520,745)):
    lay,r,d,s,L=log(run); n=L['names']; w={i for i,x in n.items() if 'Harsh Wind' in x}
    out=[]
    for t,g,sp in sorted(L['hits']):
        if sp in w and a<=t<=b:
            if out and t-out[-1][1]<3: out[-1][1]=t; out[-1][2].add(g); out[-1][3]+=1
            else: out.append([t,t,{g},1])
    print(run,[n[i]+f' {i}' for i in w],[f'{x[0]:.0f}-{x[1]:.0f}:{len(x[2])}m/{x[3]}' for x in out])
    if run=='23351536':
        tr=L['track'][L['tank']]; print([f'{t:.0f}({x:.0f},{y:.0f})' for t,x,y,_ in tr if 694<=t<=726][::2])
        print('casts',sorted({(round(t),n.get(s,s)) for g,v in L['raw'].items() for t,s,*_ in v if 697<=t<=722 and any(k in str(n.get(s,s)) for k in('Shroud','Meld','Invis','Vanish','Roar','Spirit','Wind Rush'))}))
