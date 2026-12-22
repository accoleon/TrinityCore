"""Which creature the damage dealers' casts name while pack 22 lives, +21 to +25: casts with an enemy target per player, on the boss, the pack, a core."""
import sys,collections
sys.path.insert(0,'../i1903dv')
from ref_geometry import Run
for l in range(21,26):
    r=Run('/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_%d.json'%l); nm={i:a['name'] for i,a in r.act.items()}
    c=collections.defaultdict(collections.Counter)
    for e in r.ev:
        if e['dt']=='CastsF' and e['type']=='cast' and e['sourceID'] in r.players and e.get('targetID') in nm and e['targetID'] not in r.players and 5<r.t(e)<70:
            c[r.n(e['sourceID'])][nm[e['targetID']]]+=1
    print('+%d'%l,{p:dict(v.most_common(5)) for p,v in c.items()})
    dmg=collections.defaultdict(collections.Counter)
    for e in r.ev:
        if e['dt']=='DamageDoneF' and e['type']=='damage' and e.get('targetID') in nm and e['targetID'] not in r.players and 5<r.t(e)<70: dmg['all'][nm[e['targetID']]]+=e.get('amount',0)+e.get('absorbed',0)
    print('   dmg 5-70 s, M:',{k:round(v/1e6) for k,v in dmg['all'].most_common(6)},'per s %.2fM'%(sum(dmg['all'].values())/65e6))
