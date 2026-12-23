import re,sys,math,collections as C
# echoes standing and each Spectral Slash with time relative to the last Onslaught final hit, per instance
eng={};E=C.defaultdict(dict);fin={};land={};boss={};pull=C.Counter()
for l in open('nalo.log',errors='replace'):
    m=re.match(r'INFO \[(\d+)\] i(\d+) (.*)',l)
    if not m: continue
    t,i,s=int(m[1]),int(m[2]),m[3]
    if 'engaged by' in s: eng[i]=t; E[i].clear(); pull[i]+=1; fin.pop(i,None)
    elif 'mark expires on' in s:
        k=re.search(r'at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk Creature-0-1-2825-0-247301-(\w+)',s); w=re.search(r'expires on (\w+)',s)[1]
        if k: E[i][k[3]]=(float(k[1]),float(k[2]),w)
    elif 'vanishes after' in s: E[i].pop(re.search(r'247301-(\w+)',s)[1],None)
    elif 'leaps behind' in s:
        k=re.search(r'to \(([-\d.]+), ([-\d.]+),',s); land[i]=(float(k[1]),float(k[2]))
        d=min([math.dist(land[i],e[:2]) for e in E[i].values()] or [99]); near=[(round(math.dist(land[i],e[:2]),1)) for e in E[i].values()]
        print(f"i{i}p{pull[i]} {(t-eng[i])/1000:6.1f} LAND {land[i]} echoes at {sorted(near)[:6]}")
    elif 'final hit' in s: fin[i]=t
    elif 'Spectral Slash' in s:
        g=re.search(r'247301-(\w+): Spectral Slash 1255577 on (\w+) at ([\d.]+)',s); e=E[i].get(g[1],(0,0,''))
        print(f"i{i}p{pull[i]} {(t-eng[i])/1000:6.1f}    SLASH {g[2]} at {g[3]} yd, echo {e[:2]} of {e[2]}, {(t-fin.get(i,0))/1000:.2f} s after the final hit, echo to landing {math.dist(e[:2],land[i]):.1f}")
