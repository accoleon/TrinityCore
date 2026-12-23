# nearest standing echo to each Zul'jarra landing spot, and slashes within 12 s after
import re,sys
from collections import defaultdict
for db in sys.argv[1:]:
    echo=defaultdict(dict); 
    lines=open(db+'.log',errors='replace').read().splitlines()
    out=[]
    for l in lines:
        m=re.match(r'INFO \[(\d+)\] i(\d+) (.*)',l)
        if not m: continue
        t,i,s=int(m[1]),int(m[2]),m[3]
        if 'mark expires on' in s:
            k=re.search(r'at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk Creature-0-1-2825-0-247301-(\w+)',s)
            if k: echo[i][k[3]]=(float(k[1]),float(k[2]))
        elif 'vanishes after' in s:
            echo[i].pop(re.search(r'247301-(\w+)',s)[1],None)
        elif 'evades' in s or 'engaged by' in s or 'defeated at' in s: echo[i].clear()
        elif 'leaps behind' in s:
            k=re.search(r'to \(([-\d.]+), ([-\d.]+),',s); x,y=float(k[1]),float(k[2])
            d=min([((x-a)**2+(y-b)**2)**.5 for a,b in echo[i].values()] or [99])
            out.append([t,i,x,y,len(echo[i]),round(d,1),0])
        elif 'Spectral Slash 1255577 on' in s:
            for o in reversed(out):
                if o[1]==i: 
                    if t-o[0]<16000: o[6]+=1
                    break
    out.sort(key=lambda o:o[5])
    print(db,len(out),'landings; nearest echo yd:',[ (o[1],o[4],o[5],o[6]) for o in out])
