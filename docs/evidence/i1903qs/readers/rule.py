import re,math
from collections import Counter
C={'bone':(4266.37,-5266.61),'meat':(4267.3,-5214.06),'mush':(4212.34,-5235.69)}
c=Counter(); margins=[]
for l in open('piles.txt'):
    m=re.match(r'(\w+) (\d+) ([\d.]+) (\w+) .*at \(([\d.-]+), ([\d.-]+)\) (\{.*?\})',l)
    if not m: continue
    d=eval(m[7]); 
    if len(d)<2: continue
    dc={s:math.hypot(float(m[5])-C[s][0],float(m[6])-C[s][1]) for s in d}
    s=sorted(d.values()); near=min(dc,key=dc.get); c['spot rule right',min(d,key=d.get)==m[4]]+=1; c['creature rule right',near==m[4]]+=1; margins.append(round(s[1]-s[0],1))
    if near!=m[4]: print('creature rule names',near,'logs',m[4],l.strip()[:150])
print(c); print('second nearest minus nearest, yd',sorted(margins))
