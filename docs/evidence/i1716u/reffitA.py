import json,sys,statistics as st,collections,math
files=sys.argv[1:]
pts=[]  # (kill, src, N_buff, n_heals, mode_ratio, max_ratio)
for f in files:
    d=json.load(open(f))
    for k in d['kills']:
        kid=f"{k['report']}#{k['fight']}"
        ev=sorted(k['events'],key=lambda e:e['t_s'])
        srcs={e['source'] for e in ev if e['ability']==81751 and e['type']=='heal'}
        for s in srcs:
            E=[e for e in ev if e['source']==s]
            dmg=[e for e in E if e['type']=='damage' and e.get('amount',0)>0]
            heals=[e for e in E if e['type']=='heal' and e['ability']==81751]
            buffs=[e for e in E if e['ability']==194384 and e['type'] in('applybuff','removebuff','refreshbuff')]
            arch=[e for e in E if e['ability']==81700 and e['type'] in('applybuff','removebuff')]
            dt=[e['t_s'] for e in dmg]
            on=set(); bi=0
            hi=0
            for e in dmg:
                t=e['t_s']
                while bi<len(buffs) and buffs[bi]['t_s']<=t:
                    b=buffs[bi]; bi+=1
                    if b['type']=='removebuff': on.discard(b['target'])
                    else: on.add(b['target'])
                if sum(1 for x in dt if abs(x-t)<0.1)>1: continue
                hs=[h for h in heals if 0<=h['t_s']-t<=0.08]
                if not hs: continue
                am=[h['amount'] for h in hs if h['amount']>0]
                if not am: continue
                c=collections.Counter(am); mode,cnt=c.most_common(1)[0]
                last=[a for a in arch if a['t_s']<=t]; aa=bool(last) and last[-1]['type']=='applybuff'
                pts.append((kid,s,len(on),len({h['target'] for h in hs}),mode/e['amount'],max(am)/e['amount'],cnt,e['ability'],aa))
json.dump(pts,open('/tmp/i1716u/refptsA.json','w'))
print('points',len(pts),'kills',len({p[0] for p in pts}),'priests',len({(p[0],p[1]) for p in pts}))
# use n_heals as N (heals cast = targets carrying); compare to buff count
agree=sum(1 for p in pts if p[2]==p[3]); print('buff count == heal count in',agree,'of',len(pts))
def bucket(pts,ix):
    by=collections.defaultdict(list)
    for p in pts: by[p[ix]].append(p)
    return by
for name,ix in (('heal count',3),):
    by=bucket(pts,ix)
    print('N  n  median(mode)  median(max)   [', name,']')
    for n in sorted(by):
        v=by[n]
        # only modes supported by >=2 identical heals (or N==1)
        mv=[p[4] for p in v if p[6]>=2 or n<=2]
        print(f"{n:2d} {len(v):4d} {st.median(mv) if mv else float('nan'):.3f} ({len(mv)}) {st.median(p[5] for p in v):.3f}")
