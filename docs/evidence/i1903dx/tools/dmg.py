"""Damage events of the stretch's enemies over the stored runs, from the Warcraft Logs cache (offline): per creature and ability the hits, hits per unit-minute, the +24 median unmitigated hit, targets per volley (events of one source within 0.3 s), share on the tank (the player taking most melee of the run) and missed share.
Usage: dmg.py RECON_DIR UNITS.json"""
import sys,json,statistics as st
from collections import defaultdict,Counter
sys.path.insert(0,sys.argv[1]); import recon
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=True,reserve=0,wait=False,log=lambda m:None)
units={(r['code'],r['fight']):r for r in json.load(open(sys.argv[2]))}
ids={241869,241872,241874,241876,241911,245139,245143,245145,245146,245148,245190,244889,250478,248666,272074,246591}
A=defaultdict(lambda:dict(h=0,am=[],vol=[],tank=0,runs=set(),tick=0));life=Counter();N={}
for k,c,f in recon.runs():
    try: rep=recon.load(w,c,f,False,('meta','damage'))
    except Exception as ex: print('miss',k,c,str(ex)[:60]); continue
    act={a['id']:a for a in rep['meta']['masterData']['actors']}
    mel=Counter()
    for e in rep['damage']:
        if e.get('abilityGameID')==1: mel[e['targetID']]+=1
    tank=mel.most_common(1)[0][0]
    for u in units[(c,f)]['units'].values(): life[u['id']]+=u['last']-u['first']
    last={}
    for e in rep['damage']:
        a=act.get(e.get('sourceID'));
        if not a or a.get('gameID') not in ids or e.get('type')!='damage': continue
        key=(a['gameID'],e['abilityGameID']);N[a['gameID']]=a['name'];r=A[key];r['h']+=1;r['runs'].add(c);r['tick']+=bool(e.get('tick'))
        if e['targetID']==tank:r['tank']+=1
        if k==24 and e.get('unmitigatedAmount'): r['am'].append(e['unmitigatedAmount'])
        s=(key,e['sourceID'],e.get('sourceInstance'))
        if s in last and e['timestamp']-last[s][0]<=300: last[s][1]+=1
        else:
            if s in last:r['vol'].append(last[s][1])
            last[s]=[e['timestamp'],1]
    for s,v in last.items():A[s[0]]['vol'].append(v[1])
for (i,s),r in sorted(A.items()):
    print('%d %-24s %8d hits %6d runs %2d per unit-min %6.2f  +24 median %9.0f  targets/volley %.1f  tank %3.0f%% tick %3.0f%%'%(i,N[i],s,r['h'],len(r['runs']),60*r['h']/max(life[i],1),st.median(r['am']) if r['am'] else 0,st.mean(r['vol']) if r['vol'] else 0,100*r['tank']/r['h'],100*r['tick']/r['h']))
