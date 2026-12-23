"""Had the player a bolt was thrown at already damaged that creature (or any) when the cast began? runs with damage on enemies."""
import json,sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903al'); import recon
from pathlib import Path
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=True,reserve=0,wait=False,log=lambda m:None)
M=json.load(open('more.json')); R=json.load(open('retail.json'))
more={c.split('#')[0]:int(c.split('#')[1]) for c in (l.split()[1] for l in open('/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903nz/readers/more-runs.txt'))}
F={c:f for _,c,f in recon.runs()}|more
res=C.defaultdict(C.Counter)
for r in R['runs']:
    if not r['hits']: continue
    c=r['code']; o=M[c]; npc={int(k):v for k,v in o['npc'].items()}
    hits=recon.load(w,c,F[c],False,('hits',))['hits']; casts=recon.load(w,c,F[c],False,('casts',))['casts']
    dmg=recon.load(w,c,F[c],False,('damage',))['damage']
    pl={int(k) for k in o['players']}
    acted=C.defaultdict(dict); anyact={}
    for e in hits:
        k=(e.get('targetID'),e.get('targetInstance') or 1); s=e.get('sourceID')
        if s in pl: acted[k].setdefault(s,e['timestamp'])
    first=C.defaultdict(lambda:1e18)
    for k,v in acted.items(): first[k]=min(v.values())
    for e in dmg:
        k=(e.get('sourceID'),e.get('sourceInstance') or 1); first[k]=min(first[k],e['timestamp'])
    for e in casts:
        g=npc.get(e.get('sourceID')); s=e['abilityGameID']
        if s not in(1241214,1246687,1238440,1239860,1297699) or e['type']!='cast' : continue
        k=(e['sourceID'],e.get('sourceInstance') or 1); t=e['timestamp']-(2500 if s in(1241214,1246687) else 0)
        others=[p for p,x in acted[k].items() if x<=t and p!=r['tank']]
        tg=e.get('targetID'); 
        res[s]['others acted' if others else 'only tank/none', 'tank' if tg==r['tank'] else 'acted' if acted[k].get(tg,1e18)<=t else 'not acted']+=1
for s,v in res.items(): print(s,dict(v))
