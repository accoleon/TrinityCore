"""table.py SPAWNS: for every patrol that walks more than 10 yd, the route pulls near its walk and what the rules decide (sight not counted)."""
import sys,math
S={int(l.split(',')[0]):(float(l.split(',')[2]),float(l.split(',')[3]),float(l.split(',')[4])) for l in open(sys.argv[1]) if l[0].isdigit()}
W={'11000504 Spirit of Hunger':[(4300.1,-5078),(4308.8,-5053.2),(4316.5,-5015.4),(4308.8,-5053.2),(4300.1,-5078),(4300.3,-5094.4),(4296.3,-5114.5),(4299.5,-5130.6)],
'11000565 Spirit of Hunger':[(4161.4,-5116.5),(4167.6,-5133.2),(4194.3,-5151.5),(4167.6,-5133.2),(4161.4,-5116.5),(4162.1,-5090.8),(4167,-5071.4)],
'12195065 (241869)':[(4474,-5449),(4480,-5470),(4482.5,-5488),(4478.2,-5497.8),(4474,-5508),(4460,-5512.5)],
'12195069 (241876)':[(4453.5,-5487),(4459.2,-5476),(4461.8,-5468.4),(4466.5,-5460),(4469.5,-5452),(4472.6,-5436),(4474.3,-5427.8),(4475.5,-5419)],
'11000594 Thornclaw Gatherer':[(4147,-5083),(4148.5,-5088),(4150,-5093),(4144,-5108),(4139,-5117.5),(4131.6,-5117.9)]}
R={int(l.split(':')[0]):[int(x) for x in l.strip().split(':')[1].split(',')] for l in open(sys.argv[2]) if l[0].isdigit()}
def d(p,w):
    b=1e9
    for (ax,ay),(bx,by) in zip(w,w[1:]):
        L=(bx-ax)**2+(by-ay)**2; f=max(0,min(1,((p[0]-ax)*(bx-ax)+(p[1]-ay)*(by-ay))/L)); b=min(b,math.hypot(p[0]-ax-f*(bx-ax),p[1]-ay-f*(by-ay)))
    return b
for n,w in W.items():
    print(n)
    for k,v in R.items():
        if int(n.split()[0]) in v: print('  pull',k,'holds it'); continue
        c=sorted((d(S[s],w),s) for s in v if s in S and s not in(11000594,12195069,12195065))
        if not c: continue
        if c[0][0]>45: continue
        out=[]
        for yd,s in c:
            if yd>=33: out.append(f'{s} {yd:.0f} yd clear'); continue
            x,y,_=S[s]; m=next((r for r in range(5,30,5) for b in range(12) if d((x+r*math.cos(b*math.pi/6),y+r*math.sin(b*math.pi/6)),w)>=33),None)
            out.append(f'{s} {yd:.0f} yd '+(f'moved {m} yd' if m else 'none within 25'))
        print('  pull',k,'; '.join(out))
