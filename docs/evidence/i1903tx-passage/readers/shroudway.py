"""shroudway.py DIR LOG...: the Shroud passage of the causeway in the stored logs: each member's distance to the pack behind (by its first hostile cast place), who runs ahead, own casts, seconds until the next fight, and concealment lost."""
import pickle,sys
CAUSE=(11000460,)
for r in sys.argv[2:]:
    d=pickle.load(open(f'{sys.argv[1]}/{r}.pkl','rb')); T=d['T']; pl=d['pl']; ab=d['ab']; z=d['zero']
    nm=lambda i: pl[i]['spec'].split('-')[-1][:5] if i in pl else str((d['act'].get(i) or '?'))[:18]
    sh=[e for e in T['Casts','Friendlies'] if e.get('abilityGameID')==114018 and e['type']=='cast']
    if not sh: print('==',r,'no Shroud cast'); continue
    alls=sorted((e for v in T.values() for e in v),key=lambda e:e['timestamp'])
    for e in sh:
        t0=e['timestamp']; w=[x for x in alls if t0-4000<=x['timestamp']<=t0+20000]
        f=next((x for x in w if x['timestamp']>t0 and x['type']=='damage' and x.get('targetID') in pl and x.get('sourceID') not in pl),None)
        h=next((x for x in w if x['timestamp']>t0 and x['type']=='damage' and x.get('sourceID') in pl and x.get('targetID') not in pl),None)
        own=[(round((x['timestamp']-t0)/1000,1),nm(x['sourceID']),(ab.get(x['abilityGameID']) or '?')[:14]) for x in w if x['type']=='cast' and x.get('sourceID') in pl and x['timestamp']>=t0 and (not h or x['timestamp']<h['timestamp'])]
        P=[(round((x['timestamp']-t0)/1000,1),nm(x['sourceID']),round(x['x']/100),round(x['y']/100)) for x in w if x['type']=='cast' and x.get('sourceID') in pl and x.get('x') and x['timestamp']<=t0+400]
        print('==',r,'Shroud at',round((t0-z)/1000),'by',nm(e['sourceID']),'at',(round(e.get('x',0)/100),round(e.get('y',0)/100)),'| first blow on an enemy +',h and round((h['timestamp']-t0)/1000,1),h and nm(h['sourceID']),'| first on the party +',f and round((f['timestamp']-t0)/1000,1),'\n   stand',P[-6:],'\n   casts',own[:10])
