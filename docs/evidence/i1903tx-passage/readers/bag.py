"""bag.py DIR LOG...: every artifact Gebbo's Bottomless Bag gave its bearer in the stored logs, against the bearer's own last cast, damage or heal and whether it runs as Ghost Wolf."""
import pickle,sys,collections as C
ART={1292299:'Seashell',1292300:'Totem',1306870:'Scroll',1308012:'Gralstone',1308013:'Salmon',1308014:'Voidfin'}
tot=C.Counter(); wolfs=quietw=0.0
for r in sys.argv[2:]:
    d=pickle.load(open(f'{sys.argv[1]}/{r}.pkl','rb')); T=d['T']; pl=d['pl']; z=d['zero']; ab=d['ab']
    g=[e for k in(('Buffs','Friendlies'),('Debuffs','Friendlies')) for e in T[k] if e.get('abilityGameID') in ART and e['type'] in('applybuff','applydebuff','refreshbuff','refreshdebuff')]
    for who in sorted({e['targetID'] for e in g}):
        own=sorted((e['timestamp'],e['type'],e.get('abilityGameID')) for k in(('DamageDone','Friendlies'),('Healing','Friendlies'),('Casts','Friendlies')) for e in T[k] if e.get('sourceID')==who and e.get('abilityGameID') not in ART)
        wolf=[]; on=None
        for e in sorted((e for e in T['Buffs','Friendlies'] if e.get('targetID')==who and e.get('abilityGameID')==2645),key=lambda e:e['timestamp']):
            if e['type']=='applybuff': on=e['timestamp']
            elif e['type']=='removebuff' and on: wolf.append((on,e['timestamp'])); on=None
        wolfs+=sum(b-a for a,b in wolf)/1000
        for a,b in wolf:
            ts=[a]+[t for t,_,_ in own if a<=t<=b]+[b]; quietw+=sum(max(0,y-x-500) for x,y in zip(ts,ts[1:]))/1000
        rows=[]
        for e in g:
            if e['targetID']!=who: continue
            t=e['timestamp']; near=[x for x in own if t-500<=x[0]<=t+60]; last=max((x for x in own if x[0]<=t+60),default=None)
            w=any(a<=t<=b for a,b in wolf); k=('wolf' if w else 'no wolf','own event' if near else 'quiet'); tot[k]+=1
            if not near: rows.append((round((t-z)/1000,1),ART[e['abilityGameID']],'wolf' if w else '-','last own',round((t-last[0])/1000,1) if last else None,ab.get(last[2]) if last else None))
        print('==',r,pl[who]['spec'] if who in pl else who,'gains',sum(e['targetID']==who for e in g),'quiet',len(rows),rows[:7])
print(dict(tot),'seconds as Ghost Wolf',round(wolfs),'of them quiet',round(quietw))
