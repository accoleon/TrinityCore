"""lognear.py DIR LOG...: the causeway's Shroud passage in the stored logs from the places the party's own casts name: per second the member furthest on the way, and how near each member came to each of the five sleeping creatures."""
import pickle,sys,math
C5={'Saberfang 12197001':(4862.2,4811.6),'Saberfang 12197003':(4875.9,4813.9),'Beasttamer 12197002':(4873.7,4814.6),'Beasttamer 12197000':(4865.4,4813.2),'Mystic 11000460':(4869.3,4817.9)}
for r in sys.argv[2:]:
    d=pickle.load(open(f'{sys.argv[1]}/{r}.pkl','rb')); T=d['T']; pl=d['pl']; z=d['zero']; ab=d['ab']
    for e in T['Casts','Friendlies']:
        if e.get('abilityGameID')!=114018 or e['type']!='cast' or (e['timestamp']-z)/1000<1000: continue
        t0=e['timestamp']; way={}; near={}
        for k in(('Casts','Friendlies'),('Healing','Friendlies'),('DamageDone','Friendlies')):
            for x in T[k]:
                if not(t0-1500<=x['timestamp']<=t0+15000) or x.get('sourceID') not in pl or not x.get('x') or x.get('resourceActor',1)!=1: continue
                s=(x['timestamp']-t0)/1000; m=pl[x['sourceID']]['spec'].split('-')[-1][:6]; p=(x['x']/100,x['y']/100); way.setdefault(m,{}).setdefault(int(s),(round(p[0]),round(p[1])))
                for n,c in C5.items():
                    y=math.dist(p,c); k2=(m,n)
                    if y<near.get(k2,(999,))[0]: near[k2]=(y,s)
        off=[(round((x['timestamp']-t0)/1000,1)) for x in T['Buffs','Friendlies'] if x.get('abilityGameID')==114018 and x['type']=='removebuff' and t0<x['timestamp']<t0+20000]
        print('==',r,'Shroud at',round((t0-z)/1000),'ends +',off[:1])
        for m,w in way.items(): print('  ',m,' '.join(f'+{s}:{p[1]},-{p[0]}' for s,p in sorted(w.items())),'| nearest',min(((round(v[0],1),n,f'+{v[1]:.1f}') for (mm,n),v in near.items() if mm==m)))
