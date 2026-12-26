"""grid.py SET...: ordered escapes by strike: the walk given beside the shortest one that is safe (radius + combat reach 1.5 + clearance 2) and the shortest one on the
grid of rings round the member (2 3.5 5 7 9 12 15 19 24 yd, 24 angles)."""
import sqlite3,json,math,sys,collections as C,statistics as st
RINGS=(2,3.5,5,7,9,12,15,19,24)
D=C.defaultdict(list)
for d in sys.argv[1:]:
    c=sqlite3.connect(f'file:../{d}/{d}.sqlite?mode=ro',uri=True)
    for t,g,x,y,p in c.execute("select t,guid,x,y,payload from event_row where feature='avoid' and type='hazard' and payload like '%\"what\":\"ground\"%'"):
        p=json.loads(p)
        if p['chosen']!='ordered' or p.get('hazard_x') is None: continue
        need=p['radius']+3.5;h=p['hazard_x'],p['hazard_y'];d0=math.hypot(x-h[0],y-h[1])
        if d0>=need: continue
        grid=next((r for r in RINGS if any(math.hypot(x+math.cos(a*math.pi/12)*r-h[0],y+math.sin(a*math.pi/12)*r-h[1])>need for a in range(24))),None)
        walk=math.hypot(p['spot_x']-x,p['spot_y']-y);D[p['spell'],p['spell_id'],p['radius']].append((walk,p['path_yd'],need-d0,grid or 99,p['cast_left_ms'],p['spot_x'],p['late']))
q=lambda v,f:sorted(v)[int(f*(len(v)-1))]
print('spell radius | n | walk given | path | shortest safe | shortest on the grid | time left ms')
for k,v in sorted(D.items(),key=lambda x:-len(x[1])):
    print(k,len(v),*(f"{st.median(r[i] for r in v):.1f}/{st.mean(r[i] for r in v):.1f}" for i in range(4)),st.median(r[4] for r in v),'over the grid by >1 yd',round(st.mean(r[0]>r[3]+1 for r in v),2),'grid over shortest: mean %.1f'%st.mean(r[3]-r[2] for r in v))
