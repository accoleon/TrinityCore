import sqlite3,json,bisect,collections
c=sqlite3.connect('i1903ai-bots-events.sqlite')
geo=collections.defaultdict(list)
for g,t,p in c.execute("select guid,t,payload from event where guid in (95,100) and feature='spacing' and type='posture' and json_extract(payload,'$.what')='geometry' order by t"):
    d=json.loads(p); a=d['attackers']
    geo[g].append((t, a.count('in reach, behind'), a.count('in reach, in front'), d))
steps=collections.defaultdict(list)
for g,t in c.execute("select guid,t from event where guid in (95,100) and feature='spacing' and type='step_back'"):
    steps[g].append(t)
hold=collections.Counter()
rows=collections.Counter()
for g,t,p in c.execute("select guid,t,payload from event where guid in (95,100) and feature='damage' and type='taken' and json_extract(payload,'$.kind')='melee' order by t"):
    d=json.loads(p)
    if d['outcome'] not in ('normal','crit','dodge','parry','block'): continue
    undodge = d['dodge_pct']>=100 and d['outcome']!='dodge'
    ts=[x[0] for x in geo[g]]; i=bisect.bisect_right(ts,t)-1
    if i<0: key='nogeo'
    else:
        gt,b,f,_=geo[g][i]; key=('behind>0' if b else 'behind=0')+(' fresh' if t-gt<3000 else ' stale')
    rows[(undodge,key)]+=1
for k,v in sorted(rows.items(), key=str): print(k,v)
# print geometry examples with behind
n=0
for g in geo:
    for t,b,f,d in geo[g]:
        if b>=2 and n<4:
            n+=1; print(g,t,b,f,d['x'],d['y'],d['facing'],d['target'],d['target_x'],d['target_y'],d['attackers'][:400])
print('---')
import math, re
cnt=collections.Counter()
for g in geo:
    for t,b,f,d in geo[g]:
        if b==0: continue
        dist=math.hypot(d['target_x']-d['x'], d['target_y']-d['y'])
        # attackers in reach positions
        pts=[(float(x),float(y)) for x,y in re.findall(r"\(([-\d.]+), ([-\d.]+)\) in reach", d['attackers'])]
        near=sum(1 for x,y in pts if math.hypot(x-d['x'],y-d['y'])<2.0)
        cnt[('target_far' if dist>6 else 'target_near', 'stacked' if near>=len(pts)/2 else 'spread')]+=1
print(cnt)
