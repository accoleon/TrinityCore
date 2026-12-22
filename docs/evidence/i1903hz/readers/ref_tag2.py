# References: per pull that holds the Avatar of Determination 241876: which creatures were already fighting when it was tagged (seconds before),
# the distance of each member to the tank at the tag and at each Glacial Tombs, and the tank's tomb: seconds to free, damage on tombs by whom.
import json,glob,collections,statistics,sys
R='/home/accoleon/wowmidnight-runtime/evidence/i1903hg/work/ref/ref_*.json'
S=collections.defaultdict(list)
for f in sorted(glob.glob(R)):
    d=json.load(open(f)); act={a['id']:a for a in d['actors']}; sub={a['id']:a['subType'] for a in d['actors'] if a['type']=='Player'}
    own={a['id']:a.get('petOwner') for a in d['actors']}
    ev=sorted(d['events'],key=lambda e:e['timestamp']); t0=d['t0']
    av=[i for i,a in act.items() if a.get('gameID') and 'Avatar of Det' in a['name']]
    pos=collections.defaultdict(list); npos=collections.defaultdict(list)
    for e in ev:
        if e.get('x') is None: continue
        w,inst=(e['sourceID'],e.get('sourceInstance',1)) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance',1))
        (pos[w] if w in sub else npos[w,inst]).append((e['timestamp'],e['x']/100,e['y']/100))
    tomb=[e for e in ev if e['dt']=='DebuffsF' and e['abilityGameID']==1241464]
    first=collections.OrderedDict(); who={}
    for e in ev:
        s,t=e.get('sourceID'),e.get('targetID')
        for a,i,o in ((s,e.get('sourceInstance',1),t),(t,e.get('targetInstance',1),s)):
            o=own.get(o) or o
            if a in act and a not in sub and act[a].get('type')=='NPC' and o in sub and e['type'] in('damage','applydebuff','cast') and not own.get(a) and act[a]['name'] not in('Glacial Tomb',):
                if (a,i) not in first: first[a,i]=e['timestamp']; who[a,i]=sub[o]
    P=lambda p,t:min(pos[p],key=lambda r:abs(r[0]-t))
    for k in [k for k in first if k[0] in av]:
        tg=first[k]; mel=collections.Counter(e['targetID'] for e in ev if e['dt']=='DamageTakenF' and e['abilityGameID']==1 and tg-20000<e['timestamp']<tg+60000 and e['targetID'] in sub)
        if not mel: continue
        tank=mel.most_common(1)[0][0]
        def yd(t):
            c=P(tank,t); return {sub[p]:round(((P(p,t)[1]-c[1])**2+(P(p,t)[2]-c[2])**2)**.5) for p in pos if p!=tank}
        near=[(round((v-tg)/1000,1),act[a]['name'],i) for (a,i),v in first.items() if -30000<v-tg<25000]
        alive=[]
        c=P(tank,tg)
        print(f"+{d['level']} avatar {k[1]} tag {round((tg-t0)/1000)} s by {who[k]} (tank {sub[tank]}) at world ({c[2]:.0f},{-c[1]:.0f}) members {yd(tg)}")
        print('   gather:',' '.join(f"{s:+.0f}:{n.split()[-1]}" for s,n,i in sorted(near)))
        
        for s_ in (-10,-5,0,3,6): c=P(tank,tg+s_*1000); print(f"   {s_:+d} s tank ({c[2]:.0f},{-c[1]:.0f}) {sorted(yd(tg+s_*1000).values())}",end=';')
        sq=[(v,a,i) for (a,i),v in first.items() if act[a]['name']=='The Winter Squall' and -5000<v-tg<30000]
        for v,a,i in sq: print('   Squall by',who[a,i],[(round((q[0]-tg)/1000),round(q[2]),round(-q[1])) for q in npos[a,i][:3]],end='')
        print()
        y=sorted(yd(tg).values()); S['tag2'].append(y[1])
        last=0; n=0
        end=max([e['timestamp'] for e in ev if e.get('sourceID')==k[0] and e.get('sourceInstance',1)==k[1]] or [tg])
        for e in tomb:
            if e['type']!='applydebuff' or e['timestamp']-last<7000 or not tg<=e['timestamp']<=end+1000 or e.get('sourceInstance',k[1])!=k[1]: continue
            last=t=e['timestamp']; n+=1
            held=[x['targetID'] for x in tomb if x['type']=='applydebuff' and 0<=x['timestamp']-t<2500]
            fr=[(x['timestamp']-t)/1000 for x in tomb if x['type']=='removedebuff' and x['targetID']==tank and x['timestamp']>t][:1] if tank in held else None
            q=yd(t); dl=sorted(v for m,v in q.items() if m not in('Shaman',))
            S['tomb_near'].append(dl[0]); S['tomb_2nd'].append(dl[1]); S['tomb_max'].append(max(q.values()))
            if n==1: S['first'].append((t-tg)/1000)
            if fr: S['free'].append(fr[0])
            c=P(tank,t); print(f"   tank at ({c[2]:.0f},{-c[1]:.0f}) tombs {n} at +{(t-tg)/1000:.1f} s: yd from the tank {q}; tank free after {fr}")
for k,v in S.items(): v=sorted(v); print(k,'n',len(v),'min %.1f median %.1f p75 %.1f p90 %.1f max %.1f'%(v[0],v[len(v)//2],v[len(v)*3//4],v[len(v)*9//10],v[-1]))
