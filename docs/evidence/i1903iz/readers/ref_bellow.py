import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)));import ref_hits as X,bisect,collections as C
from ref_throws_cfg import REF
RAID={97462:'Rally',98008:'SLT',108280:'HTT',114052:'Asc',51052:'AMZ',196718:'Darkness',31821:'AuraMastery',198838:'EarthenWall',207399:'AncProt',114050:'x',157153:'CBT',192077:'WindRush',5394:'HST',1307578:'Vessel',374251:'?',383013:'PCT',1236616:'pot',378081:'NS',443454:'AncSwift',73685:'UL',1267068:'SST'}
OWN={108271:'Astral',118038:'DbtS',1966:'Feint',5277:'Evasion',31224:'Cloak',22812:'Barkskin',61336:'SurvInst',5487:'Bear',498:'DivProt',403876:'DivProt',642:'Bubble',184662:'ShVeng',48792:'IBF',48707:'AMS',198589:'Blur',212800:'Blur',23920:'SR',190456:'IP',386208:'DefSt',49039:'Lich',185311:'Vial',205191:'EyeEye',633:'LoH',6262:'HS',271884:'pot',1234768:'pot'}
for sel,(a,b) in REF.items():
    r=X.mpc.resolve_ref(sel,X.mpc.WclCache(X.mpc.runtime_root()/'cache'/'warcraftlogs'));pl=r.players();fs=r.fs;P=r.positions();_,ab=r.master()
    nm={k:v['spec'].split('-')[1][:6] for k,v in pl.items()};mx={m:X.med([q[5] for q in P.get(f'{m}.0',[]) if q[5] and a<q[0]<b]) for m in pl}
    dt=[(fs(e['timestamp']),e) for e in r.events('DamageTaken','Friendlies',a-12,b,check=False) if e['type']=='damage'];ca=[(fs(e['timestamp']),e) for e in r.events('Casts','Friendlies',a-15,b,check=False) if e['type']=='cast']
    dth=[(round(fs(e['timestamp'])-a,1),nm.get(e['targetID'])) for e in r.events('Deaths','Friendlies',a,b,check=False)]
    bel=[]
    for t,e in dt:
        if e['abilityGameID'] in(1234681,1235125) and not e.get('tick') and (not bel or t-bel[-1]>15): bel.append(t)
    off=bel[0]-9 if bel else a
    print('##',r.label,nm.values(),f'fight {b-a} deaths',dth)
    for n,t in enumerate(bel,1):
        rc=[(RAID[e['abilityGameID']],round(x-t,1)) for x,e in ca if e['abilityGameID'] in RAID and e['abilityGameID'] not in(5394,73685,1267068) and -14<x-t<12]
        row=[]
        for m in pl:
            v=P.get(f'{m}.0',[]);i=bisect.bisect(v,[t-.05])-1;h=v[i][4]/v[i][5] if i>=0 and v[i][5] else 1
            hit=[e for x,e in dt if e['targetID']==m and e['abilityGameID'] in(1234681,1235125) and not e.get('tick') and abs(x-t)<.6]
            low=min([q[4]/q[5] for q in v if t<=q[0]<t+9 and q[5]] or [1]);sp=sum(1 for x,e in dt if e['targetID']==m and e['abilityGameID']==1234846 and t-3<x<t+8)
            tot=sum(e.get('amount',0) for x,e in dt if e['targetID']==m and t-.1<=x<t+9)/mx[m]
            own=[(OWN[e['abilityGameID']],round(x-t,1)) for x,e in ca if e['sourceID']==m and e['abilityGameID'] in OWN and -9<x-t<6]
            row.append(f"{nm[m]} {h:.2f}->{low:.2f} hit {sum(e.get('amount',0) for e in hit)/mx[m]:.2f}+{sum(e.get('absorbed',0) for e in hit)/mx[m]:.2f} tot {tot:.2f} sp{sp} {own or ''}")
        print(f"  b{n} {t-off:5.1f} {'hearty' if any(e['abilityGameID']==1235125 for x,e in dt if abs(x-t)<.5) else ''} raid {rc}\n      "+' | '.join(row))
