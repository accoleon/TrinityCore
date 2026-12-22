import sys
sys.path.insert(0,'/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp')
from lib import *
LUST={2825,32182,80353,390386,264667,466904,272678}
CD={97462:'Rally',98008:'SLT',108280:'HTT',107574:'Avatar',446035:'Bladestorm',102543:'IncarnFeral',106951:'Berserk',13750:'AR',51690:'KSpree',381989:'KIR',1277933:'o1277933',132578:'Niuzao',322109:'ToD',115203:'FortBrew',115399:'BlackOx',1261867:'f1261867',271877:'BladeRush',1291894:'trVessel',1297760:'trHeart',1297761:'trHeart',22812:'Barkskin',118038:'DbtS',5277:'Evasion',31224:'Cloak',108271:'Astral'}
rows=[]
for rid in sys.argv[1:]:
    try: r=ref(rid)
    except Exception as e: print(rid,'ERR',e); continue
    pl=r.players(); rec=r.record or {}
    act,ab=r.master()
    boss=[x for x in rec.get('pulls',[]) if x.get('boss')=="The Hoardmonger"]
    B=boss[0]['fight_start_s'] if boss else None
    print('##',rid,'+',rec.get('mythic_level'),'boss at',B, {k:v for k,v in (boss[0] if boss else {}).items() if k in('fight_end_s','duration_s','kill')})
    if B is None: continue
    casts=[(r.fs(e['timestamp']),e['sourceID'],e.get('abilityGameID')) for e in r.events("Casts","Friendlies",check=False) if e['type']=='cast' and e.get('sourceID') in pl]
    print('  coverage casts to', round(max(t for t,_,_ in casts)))
    print('  LUST at',[(round(t),'rel boss',round(t-B)) for t,s,a in casts if a in LUST])
    if len(sys.argv)<4:
        for p,v in pl.items():
            print('  ',v.get('spec') if isinstance(v,dict) else v, ' '.join(f"{CD[a]}:{t-B:.0f}" for t,s,a in casts if s==p and a in CD and -260<t-B<300))
    hits={}
    for e in r.events("DamageDone","Friendlies",B-150,B+320,check=False):
        k=(e.get('targetID'),e.get('targetInstance') or 1); t=r.fs(e['timestamp'])
        if k[0] in pl: continue
        h=hits.setdefault(k,[t,t,0]); h[1]=t; h[2]+=e.get('amount',0)
    if len(sys.argv)<4:
        for k,h in sorted(hits.items(),key=lambda z:z[1][0]):
            if h[1]>B-5 and h[0]<B+120: print('   ',act.get(k[0],{}).get('name'),k[1],'first',round(h[0]-B,1),'last',round(h[1]-B,1),'dmg M',round(h[2]/1e6,1))
