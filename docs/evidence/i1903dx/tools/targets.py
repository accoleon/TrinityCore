"""Cast targets and the caster's move across a cast, per entry and spell, over the 24 runs with positions. Usage: targets.py RECON_DIR ENTRY:SPELL ..."""
import sys,math,statistics as st
from collections import Counter,defaultdict
sys.path.insert(0,sys.argv[1]); import recon
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=True,reserve=0,wait=False,log=lambda m:None)
P=[tuple(map(int,a.split(':'))) for a in sys.argv[2:]]
R={p:dict(t=Counter(),mv=[],hp=[],n=0,vol=[]) for p in P}
for k,c,f in recon.runs():
    try: rep=recon.load(w,c,f,False,('meta','damage','casts'))
    except Exception: continue
    act={a['id']:a for a in rep['meta']['masterData']['actors']}
    mel=Counter(e['targetID'] for e in rep['damage'] if e.get('abilityGameID')==1); tank=mel.most_common(1)[0][0]
    pos=defaultdict(list)
    for e in rep['casts']:
        a=act.get(e.get('sourceID'))
        if a and 'x' in e and e.get('resourceActor',1)==1: pos[(e['sourceID'],e.get('sourceInstance'))].append((e['timestamp'],*recon.pos(e)))
    for e in rep['casts']:
        a=act.get(e.get('sourceID'))
        if not a or e['type']!='cast': continue
        key=(a.get('gameID'),e['abilityGameID'])
        if key not in R: continue
        r=R[key];r['n']+=1; t=e.get('targetID')
        r['t']['tank' if t==tank else 'none' if t in (None,-1) else 'self' if t==e['sourceID'] else 'other']+=1
        L=pos[(e['sourceID'],e.get('sourceInstance'))]; b=[p for p in L if p[0]<=e['timestamp']]; n=[p for p in L if e['timestamp']+300<p[0]<e['timestamp']+6000]
        if b and n: r['mv'].append(math.dist(b[-1][1:],n[0][1:]))
for p,r in R.items(): print(p,r['n'],dict(r['t']),'moved after cast median %.1f p90 %.1f'%(st.median(r['mv']),sorted(r['mv'])[int(.9*len(r['mv']))]) if r['mv'] else '')
