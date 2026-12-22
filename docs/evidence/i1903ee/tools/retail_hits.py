"""Every damage event of an enemy creature on the party over the 54 pooled runs (docs/evidence/i1903al/recon.py, Warcraft Logs cache, offline).
Usage: retail_hits.py OUT.json   -> [[key, code, gameID, ability, unmitigated, mitigated, amount, absorbed, hitType, tick, isAoE, target, blocked, t_ms, sourceID, sourceInstance, targetIsPlayer]]"""
import sys,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903al')); import recon
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=True,reserve=0,wait=False,log=lambda m:None)
out=[];names={}
for k,c,f in recon.runs():
    rep=recon.load(w,c,f,False,('meta','damage'))
    act={a['id']:a for a in rep['meta']['masterData']['actors']}
    t0=rep['meta']['fights'][0]['startTime']
    for e in rep['damage']:
        if e.get('type')!='damage': continue
        a=act.get(e.get('sourceID')); g=a['gameID'] if a and not a.get('petOwner') else 0
        if a: names[a['gameID']]=a['name']
        out.append([k,c,g,e['abilityGameID'],e.get('unmitigatedAmount',0),e.get('mitigated',0),e.get('amount',0),e.get('absorbed',0),e.get('hitType'),int(bool(e.get('tick'))),int(bool(e.get('isAoE'))),e['targetID'],e.get('blocked',0),e['timestamp']-t0,e.get('sourceID'),e.get('sourceInstance'),int(e['targetID'] not in act)])
json.dump({'names':names,'rows':out},open(sys.argv[1],'w'))
print(len(out))
