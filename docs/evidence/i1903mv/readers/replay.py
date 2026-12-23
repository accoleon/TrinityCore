"""replay.py PICKLES: the changed rules over the recorded keys; seconds saved per key and correction (an estimate).
healer: a hold of a healer that lasts 120 s at 0.35 % mana a second over 25 % (>= 67 %) at 80 % health or more does not begin.
draw: a leg that ends far from its creature with the taunt ready ends after 2.5 s of standing.
wind: a pull held "wind_first" walks on to the shelter nearest the pack's that it reaches 3 s before the wind; the
      yards gained are walked before the wind instead of after it. Shelter places: the tanks' places at shelter.arrive.
gate: read by hand from the timelines (GATE below)."""
import sys,pickle,math,re,collections as C
GATE={'aa':[('errand walked in circles',24)],'ca':[("the puller's far urn",18)],'cb':[('barrel passed by 43 yd off, fetched alone later',13),('own leap ended the errand',4)]}
K=('aa','ca','cb');P={k:pickle.load(open(f'{sys.argv[1]}/{k}.pkl','rb')) for k in K}
at=C.defaultdict(list)
for p in P.values():
    for e in p['ev']:
        if e[2:4]==('shelter','arrive') and e[4].get('tank') and e[5] is not None:at[e[4]['order']].append((e[5],e[6]))
at={o:(sorted(x for x,y in v)[len(v)//2],sorted(y for x,y in v)[len(v)//2]) for o,v in at.items()}
tot={}
for k,p in P.items():
    r=C.defaultdict(list);held=None;last=None
    for e in p['ev']:
        d=e[4]
        if e[2:4]==('pull','healer_hold'):
            if d['result']=='held':
                m=re.search(r'(\d+)% mana (\d+)% health',d.get('waiting',''));held=(e[0],int(m[1]),int(m[2])) if m else None
            elif d['result']=='ready' and held:
                if held[1]>=67 and held[2]>=80:r['healer'].append((round(held[0]),d['seconds']))
                held=None
        if e[2:4]==('pull','chain') and d.get('why')=='no_join':
            tank=[q for q in p['ev'] if q[1]==e[1] and q[5] is not None and e[0]-14<=q[0]<=e[0]]
            end=(tank[-1][5],tank[-1][6]);still=min(q[0] for q in tank if all(math.dist((z[5],z[6]),end)<1 for z in tank if z[0]>=q[0]))
            r['draw'].append((round(e[0]),max(0,e[0]-still-2.5)))
        if e[2:4]==('shelter','leave') and d.get('why')=='wind_first' and d.get('kind')=='pull' and (last is None or e[0]-last>40):
            last=e[0];f,t=at.get(d['from_order']),at.get(d['to_order'])
            if not f or not t:continue
            best=max([0]+[math.dist(f,t)-math.dist(q,t) for q in at.values() if 1.15*math.dist(f,q)/7*1000+3000<=d['ms_until_wind'] and math.dist(f,t)-math.dist(q,t)>=20])
            r['wind'].append((round(e[0]),best/7))
    r['gate']=[(w,s) for w,s in GATE[k]]
    tot[k]=r
print('seconds saved (estimate)\ncause   '+''.join(f'{k:>8}' for k in K))
for c in('gate','healer','wind','draw'):print(f'{c:8}'+''.join(f'{sum(s for _,s in tot[k][c]):8.1f}' for k in K))
print('all     '+''.join(f'{sum(s for v in tot[k].values() for _,s in v):8.1f}' for k in K))
for k in K:
    for c,v in tot[k].items():print(k,c,', '.join(f'{w}: {s:.1f}' for w,s in v))
