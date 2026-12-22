"""Route pull 22 carried into Sentinel of Winter: per run, each carried creature's positions, death, damage to the party and damage taken; and the boss's share."""
import sys,math,collections,statistics as st
sys.path.insert(0,'../i1903dv')
from ref_geometry import Run,dist
D='/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_%d.json'
OWN={"Sentinel of Winter","Fractured Shivercore","Raging Squall"}
for l in range(19,26):
    r=Run(D%l); B=(r.boss[0],0)
    names={i:a['name'] for i,a in r.act.items()}
    dm=collections.defaultdict(float); last={}; first={}; mx={}; hit=collections.defaultdict(lambda: collections.defaultdict(float)); start={}
    bossd=collections.defaultdict(float)
    sw=collections.Counter(e['targetID'] for e in r.ev if e['dt']=='DamageTakenF' and e.get('abilityGameID')==1 and e.get('sourceID')==r.boss[0]);tank=sw.most_common(1)[0][0]
    for e in r.ev:
        t=r.t(e)
        if e['dt']=='DamageDoneF' and e['type']=='damage' and e.get('targetID') not in r.players:
            k=(e['targetID'],e.get('targetInstance',0)); 
            if 'maxHitPoints' in e and e.get('resourceActor')==2: mx[k]=e['maxHitPoints']; start.setdefault(k,(t,e['hitPoints']/e['maxHitPoints']))
            amt=e.get('amount',0)+e.get('absorbed',0)
            dm[k]+=amt; last[k]=t; first.setdefault(k,t); 
            if k[0]==r.boss[0]: bossd[int(t//10)]+=amt
        if e['dt']=='DamageTakenF' and e['type']=='damage' and e['targetID'] in r.players:
            k=(e.get('sourceID'),e.get('sourceInstance',0)); hit[k][(e['targetID']==tank, e['abilityGameID'])]+=e.get('unmitigatedAmount',0) or 0
            hit[k][('land',e['targetID']==tank)]+=e.get('amount',0)+e.get('absorbed',0)
    ab={a['gameID']:a['name'] for a in r.d['abilities']}
    print('\n+%d %.0fs  boss max %.0fM dmg %.0fM'%(l,r.len,mx.get(B,mx.get((B[0],1),0))/1e6,sum(v for k,v in dm.items() if k[0]==B[0])/1e6))
    for k in sorted(dm,key=lambda k:last[k]):
        n=names.get(k[0],'?')
        if n in OWN or dm[k]<3e6 : continue
        p=[(x[0],x[1:3]) for x in r.pos[k]] 
        out=[]
        for t in range(-6,130,12):
            q=r.at(k,t,3); b=r.at(B,t,4)
            if q: out.append('%d(%.0f,%.0f)%s'%(t,*q,'' if not b else ' b%.0f'%dist(q,b)))
        print('  %s.%d maxhp %.1fM hp@first %.0f%%@%.0f  dmg %.1fM first %.0f last %.0f | tank unmit %.1fM land %.1fM, others unmit %.1fM land %.1fM %s'%(n,k[1],mx.get(k,0)/1e6,100*start.get(k,(0,0))[1],start.get(k,(0,0))[0],dm[k]/1e6,first[k],last[k],
          sum(v for a,v in hit[k].items() if a[0] is True)/1e6,hit[k][('land',True)]/1e6,sum(v for a,v in hit[k].items() if a[0] is False)/1e6,hit[k][('land',False)]/1e6,
          {ab.get(a[1],a[1]):round(v/1e6,1) for a,v in hit[k].items() if a[0]!='land' and v>5e5}))
        print('      ',' '.join(out))
    tot=[bossd[i]/10e6 for i in range(0,int(r.len//10))]
    print('  boss dps per 10 s (M/s):',' '.join('%.1f'%x for x in tot))
    deaths=[(round(r.t(e)),r.n(e['targetID'])) for e in r.ev if e['dt']=='DeathsF']; print('  deaths',deaths)
