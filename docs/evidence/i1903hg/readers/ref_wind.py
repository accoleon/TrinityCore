# Reference players at each wind: ticks of Harsh Winds, and which shelter (or none) each stands in 1 s after its start
import json,glob,math,collections,re
src=open('/home/accoleon/wowmidnight/stacks/active/i1903hg/tree/src/server/scripts/QuelThalas/DenOfNalorakk/instance_den_of_nalorakk.cpp').read()
blk=src[src.index('constexpr ShelterPatch ShelterPatches[]'):]; blk=blk[:blk.index('};')]
S=[tuple(float(v) for v in re.findall(r'-?\d+\.?\d*',l.split('//')[0].replace('f',''))) for l in blk.splitlines() if l.strip().startswith('{ ') or l.strip().startswith('{')][0:]
S=[s for s in S if len(s)>=5]
for f in sorted(glob.glob('../ref/ref_*.json')):
    d=json.load(open(f)); sub={a['id']:a['subType'] for a in d['actors'] if a['type']=='Player'}
    ev=[e for e in d['events'] if e.get('x') is not None]
    pos=collections.defaultdict(list)
    for e in ev:
        w=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
        if w in sub: pos[w].append((e['timestamp'],e['y']/100,-e['x']/100))
    ticks=sorted((e['timestamp'],e['targetID'],e.get('amount',0)) for e in d['events'] if e['dt']=='DamageTakenF' and e['abilityGameID']==1252825)
    print('+%d'%d['level'],'ticks',len(ticks),[(round((t-d['t0'])/1000),sub.get(p)) for t,p,a in ticks])
    # wind starts from Sheltered / Harsh Winds debuffs on players
    deb=[(e['timestamp'],e['type'],e['abilityGameID'],e['targetID']) for e in d['events'] if e['dt']=='DebuffsF' and e['abilityGameID'] in(1252825,1233904,1252824)]
    st=sorted({round((t-d['t0'])/1000) for t,ty,a,p in deb if ty=='applydebuff' and a==1252825})
    print('   winds debuff applied',st)
    if not ticks: continue
    # phase: the period is 50 s; print the positions every 50 s through the stretch, anchored at the first debuff
    a=min([t for t,ty,x,p in deb if ty=='applydebuff' and x==1252825] or [ticks[0][0]])
    k0=int((a-d['t0'])//50000)
    for k in range(-k0,12):
        t=a+k*50000
        out=[]
        for p,L in pos.items():
            q=min(L,key=lambda r:abs(r[0]-(t+3000)))
            if abs(q[0]-t-3000)>4000: continue
            sh=next((int(s[4]) for s in S if ((q[1]-s[0])/s[2])**2+((q[2]-s[1])/s[3])**2<=1.0),0)
            out.append(f"{sub[p][:4]}({q[1]:.0f},{q[2]:.0f})s{sh}")
        n=sum(1 for z in ticks if t-500<=z[0]<=t+11000)
        if out: print(f"   wind at {(t-d['t0'])/1000:.0f}: ticks {n} "+' '.join(out))
