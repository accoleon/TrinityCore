import re,math,glob
from collections import Counter,defaultdict
S={'Bone':(4261.8,-5261.9),'Meat':(4263.7,-5218.5),'Mushroom':(4217.9,-5235.4)}
import sys
for f in sys.argv[1:]:
    used=defaultdict(set); c=Counter(); seen=defaultdict(int)
    for l in open(f,errors='ignore'):
        m=re.search(r'\[(\d+)\] The Hoardmonger (\S+) instance (\d+): leaps to the (\w+) Pile ([\d.]+) yd from \(([\d.-]+), ([\d.-]+)\)',l)
        if not m: continue
        k=(m[3],m[2]); 
        if len(used[k])==3: used[k]=set()
        d={s:round(math.hypot(float(m[6])-p[0],float(m[7])-p[1]),1) for s,p in S.items() if s not in used[k]}
        near=min(d,key=d.get); order=len(used[k]); used[k].add(m[4]); c[(order+1,m[4],'same' if near==m[4] else 'should be '+near)]+=1
        if near!=m[4]: print(f[-14:],'inst',m[3],'mark',order+1,'chose',m[4],d,'at',m[6],m[7])
    print(f,sorted(c.items()))
