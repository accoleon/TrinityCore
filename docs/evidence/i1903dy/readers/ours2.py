# per Feast cast and member: pickle rows
import sqlite3,json,collections,pickle,bisect,sys
CL={1:'Warrior',4:'Rogue',7:'Shaman',10:'Monk',11:'Druid'}
rows=[]
for d,runs in (('dd','3,5'),('df','2,3'),('dn','3')):
    c=sqlite3.connect(f'{d}.sqlite')
    party24=set()
    for r,p in c.execute(f"select run_id,payload from event where run_id in ({runs}) and subsystem='Group' and feature='run' and type='keystone' and payload like '%running%'"):
        p=json.loads(p)
        if p['level']==24: party24.add((r,p['holder'][-2:]))
    bots={g:(n,cl) for g,n,cl in c.execute("select guid,name,class from bot")}
    g2={n:g for g,(n,cl) in bots.items()}
    dmg=collections.defaultdict(list); heal=collections.defaultdict(list)
    for r,t,g,x,y,p in c.execute(f"select run_id,t,guid,x,y,payload from event where run_id in ({runs}) and subsystem='Combat' and feature='damage' and type='taken' order by t"):
        n=bots[g][0]
        if (r,n[-2:]) in party24: dmg[(r,g)].append((t,json.loads(p),x,y))
    for r,t,g,p in c.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and subsystem='Combat' and feature='heal' and type='done' order by t"):
        p=json.loads(p); tg=g2.get(p['target'])
        if tg and p['effective']: heal[(r,tg)].append((t,p['effective'],bots[g][0],p['spell']))
    beg=collections.defaultdict(list)
    for r,t,p in c.execute(f"select run_id,t,payload from event where run_id in ({runs}) and subsystem='Combat' and feature='timeline' and type='enemy_cast_begin' and (payload like '%:1238687,%' or payload like '%:1238801,%' or payload like '%:1238760,%')"):
        p=json.loads(p); near=p.get('nearest') or ''; beg[(r,near[-2:],p['spell'])].append((t,p))
    parties=collections.defaultdict(list)
    for (r,g) in dmg: parties[(r,bots[g][0][-2:])].append(g)
    for (r,pa),ms in parties.items():
        ticks=[]
        for g in ms:
            for t,p,x,y in dmg[(r,g)]:
                if p['spell']==1238725: ticks.append((t,p['source_guid'],g))
        ticks.sort(); casts=[]
        for t,sg,g in ticks:
            for k in casts:
                if k['sg']==sg and t-k['t0']<5500: k['ticks'].append((t,g)); break
            else: casts.append(dict(sg=sg,t0=t,ticks=[(t,g)]))
        for k in casts:
            t0=k['t0']
            for g in ms:
                D=dmg[(r,g)]; H=heal[(r,g)]
                i=bisect.bisect_left(D,t0-6000,key=lambda z:z[0]); win=[z for z in D[i:i+400] if z[0]<=t0+8000]
                j=bisect.bisect_left(H,t0-6000,key=lambda z:z[0]); hw=[z for z in H[j:j+400] if z[0]<=t0+8000]
                rows.append(dict(set=d,run=r,party=pa,cls=CL[bots[g][1]],g=g,t0=t0,sg=k['sg'],dmg=win,heal=hw,ncast=len(casts)))
    print(d,len(party24),len(rows),flush=True)
pickle.dump(rows,open('ours_feast.pkl','wb'))
