import json,glob,math,re,collections
# spawn positions: base inserts then updates in file order
T='/home/accoleon/wowmidnight/stacks/active/i1903hg/tree/sql/updates/world/master/'
import os
P={}
for f in sorted(os.listdir(T)):
    s=open(T+f,errors='replace').read()
    if '2825' not in s and '1219' not in s: continue
    m=re.search(r'@CGUID *:= *(\d+)',s)
    base=int(m[1]) if m else None
    if base:
        for off,e,x,y,z in re.findall(r'\(@CGUID\+(\d+), *(\d+), *2825,.*?(-?\d{4}\.\d+), *(-\d{4}\.\d+), *(-?\d+\.\d+)',s): P[base+int(off)]=(int(e),float(x),float(y),float(z),f)
    for x,y,g in re.findall(r"`position_x`=(-?[\d.]+), `position_y`=(-?[\d.]+), `position_z`=[-\d.]+ WHERE `guid`=(\d+)",s):
        g=int(g)
        if g in P: P[g]=(P[g][0],float(x),float(y),0,f)
want=[12195000+i for i in range(50,93)]
R={}
for f in sorted(glob.glob('../ref/ref_*.json')):
    d=json.load(open(f)); pl={a['id'] for a in d['actors'] if a['type']=='Player'}
    R[d['level']]=[((e['timestamp']-d['t0'])/1000,e['y']/100,-e['x']/100,e['sourceID'] if e.get('resourceActor')==1 else e['targetID']) for e in d['events'] if e.get('x') is not None and ((e.get('resourceActor')==1 and e['sourceID'] in pl) or (e.get('resourceActor')==2 and e.get('targetID') in pl))]
for g in want:
    if g not in P: print(g,'?'); continue
    e,x,y,z,f=P[g]
    print(g,e,f"({x:.0f},{y:.0f})",{k:"%.0f@%.0f"%min((math.dist((r[1],r[2]),(x,y)),r[0]) for r in v) for k,v in R.items()})
