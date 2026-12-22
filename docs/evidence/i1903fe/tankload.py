"""The tank's damage per second at +24: reference windows round Sentinel of Winter with the carried pack, by source, and its health."""
import sys,collections
sys.path.insert(0,'../i1903dv')
from ref_geometry import Run
for l in range(21,26):
    r=Run('/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_%d.json'%l); names={i:a['name'] for i,a in r.act.items()}
    tank=collections.Counter(e['targetID'] for e in r.ev if e['dt']=='DamageTakenF' and e.get('abilityGameID')==1 and e.get('sourceID')==r.boss[0]).most_common(1)[0][0]
    un=collections.defaultdict(float); ld=collections.defaultdict(float); hp=collections.defaultdict(lambda:1.0)
    for e in r.ev:
        if e['dt']!='DamageTakenF' or e['type']!='damage' or e['targetID']!=tank: continue
        w=int(r.t(e)//20)
        if e.get('maxHitPoints') and e.get('resourceActor')==2: hp[w]=min(hp[w],e['hitPoints']/e['maxHitPoints'])
        if e['abilityGameID']==124255: continue
        n=names.get(e.get('sourceID'),'?'); k='boss' if e.get('sourceID')==r.boss[0] or 'Shiver' in n or 'Squall' in n else 'pack'
        un[w,k]+=e.get('unmitigatedAmount',0) or 0; ld[w,k]+=e.get('amount',0)+e.get('absorbed',0)
    print('+%d per 20 s: unmitigated boss+pack M/s | landed before absorbs M/s | lowest health %%'%l)
    for w in range(-1,8): print('  %4d: %.2f+%.2f | %.2f+%.2f | %.0f'%(w*20,un[w,'boss']/2e7,un[w,'pack']/2e7,ld[w,'boss']/2e7,ld[w,'pack']/2e7,100*hp[w]))
