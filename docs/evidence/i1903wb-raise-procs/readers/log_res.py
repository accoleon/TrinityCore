from wl import *
import collections,statistics
RES={20484:'Rebirth',61999:'Raise Ally',391054:'Intercession'}
SOUL=20707
rows=[]
for r in RUNS:
    try: f=ref(r);pl=f.players()
    except BaseException as e: continue
    A,ab=f.master();fs=f.fs
    dead=[(fs(e['timestamp']),e['targetID'],e.get('killingAbilityGameID')) for e in f.events('Deaths','Friendlies',check=False) if e['type']=='death' and e.get('targetID') in pl]
    tk=f.events('DamageTaken','Friendlies',check=False);cs=f.events('Casts','Friendlies',check=False)
    try: hl=f.events('Healing','Friendlies',check=False)
    except BaseException: hl=[]
    ec=f.events('Casts','Enemies',check=False)
    for td,g,kill in dead:
        nextd=[t for t,h,_ in dead if h==g and t>td+.5]
        c=[(fs(e['timestamp']),e['sourceID'],e['abilityGameID']) for e in cs if e['type']=='cast' and e.get('abilityGameID') in RES and e.get('targetID')==g and td<=fs(e['timestamp'])<td+400]
        if not c: 
            rows.append((r,level(r),pl[g]['spec'],td,None));continue
        tc,by,sp=c[0]
        # first sign of life: own cast, damage taken, heal received
        up=[(fs(e['timestamp']),'cast '+str(ab.get(e['abilityGameID']))) for e in cs if e.get('sourceID')==g and fs(e['timestamp'])>tc and e['type'] in('cast','begincast')]
        up+=[(fs(e['timestamp']),'hit') for e in tk if e.get('targetID')==g and e['type']=='damage' and fs(e['timestamp'])>tc]
        up+=[(fs(e['timestamp']),'heal') for e in hl if e.get('targetID')==g and e['type']=='heal' and fs(e['timestamp'])>tc]
        up.sort();u=up[0] if up else None
        h=[(round(fs(e['timestamp'])-u[0],2),ab.get(e['abilityGameID']),e['abilityGameID'],e.get('amount'),'tick' if e.get('tick') else '') for e in tk if u and e.get('targetID')==g and e['type']=='damage' and u[0]<=fs(e['timestamp'])<=u[0]+5]
        dn=[round(t-u[0],1) for t in nextd if u][:1]
        rows.append((r,level(r),pl[g]['spec'],td,(sp,tc-td,u[0]-tc,u[1],h,dn)))
        # strikes on others between the cast and the standing up within 25 yd of the corpse
        ot=collections.Counter(ab.get(e['abilityGameID']) for e in tk if e['type']=='damage' and e.get('targetID') in pl and e['targetID']!=g and u and tc<=fs(e['timestamp'])<=u[0] and e.get('abilityGameID')!=1)
        print(r,'+%d'%level(r),pl[g]['spec'],'dead %.1f by %s'%(td,ab.get(kill)),RES[sp],'after %.1f'%(tc-td),'up %+.2f by %s'%(u[0]-tc,u[1]),'dies again',dn,'| hits in 5 s',h[:7],'| on others while it waits',dict(ot.most_common(5)))
n=[x for x in rows if x[4]]
print(len(rows),'deaths',len(n),'raised in combat; wait median %.2f'%statistics.median(x[4][2] for x in n),sorted(round(x[4][2],1) for x in n));print('died within 10 s',sum(1 for x in n if x[4][5] and x[4][5][0]<=10))
