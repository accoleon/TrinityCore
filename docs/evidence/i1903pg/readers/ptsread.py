import re,math
n=''
for l in open('/tmp/pts.out'):
    if l.startswith('## '): n=l[3:].strip(); continue
    m=re.search(r'walkcheck map (\d+) \(([\d.]+),(-[\d.]+),.*?\) -> \(([\d.]+),(-[\d.]+),.*?verdict=(\S+).*? at=\(([\d.-]+),([\d.-]+)\).*grids_loaded=(\d)',l)
    if m:
        x,y,x2,y2=map(float,m.groups()[1:5]); print(f"map {m[1]} grids {m[9]} {n:36} ({x:.1f},{y:.1f})->({x2:.1f},{y2:.1f}) {m[6]}", '' if m[6]=='ok' else f"at ({m[7]},{m[8]}) after {math.hypot(float(m[7])-x,float(m[8])-y):.0f} yd")
    elif 'gen :' in l or 'nearest' in l: print(n,l.strip()[:170])
