import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903ho/work/readers')
from common import *
for P in parties():
    if P.o is None: continue
    D=[d for d in P.ev("feature='death' and type='died'") if d[1]==P.tank]
    if not D: continue
    t0=D[0][0]; print('==',P.suf)
    rf=[r for r in P.ev("feature='rotation' and type='cast_refused'") if r[1]==P.tank and t0-5000<=r[0]<=t0]
    if rf: print('  first refused',round((rf[0][0]-t0)/1000,1),json.dumps(rf[0][5])[:420])
    print('  results',collections.Counter(str(r[5].get('cast_result',r[5].get('result_id',r[5].get('code')))) for r in rf))
    a=[r for r in P.c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and feature='metrics' and type='aura'",(P.run,P.tank,t0-7000,t0))]
    for t,p in a:
        q=json.loads(p)
        if q['what']=='apply': print('   %5.1f'%((t-t0)/1000),q['spell'],q.get('caster'),q.get('max_duration_ms'),end=';')
    print()
    # hits on the tank by creature spell/melee in the last 7 s
    print('  hits',' '.join(f"{(r[0]-t0)/1000:.1f}:{(r[5].get('source') or '?').split()[-1][:6]}/{r[5].get('spell') or 'melee'}/{r[5]['damage']/r[5]['max_hp']*100:.0f}" for r in P.ev("feature='damage' and type='taken'") if r[1]==P.tank and t0-5500<=r[0]<=t0 and r[5].get('source_entry')))
