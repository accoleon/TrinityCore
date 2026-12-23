"""The two logged keys beside ours: hits and damage from the abilities an escape leaves, and the swing time lost to gaps, per role."""
import importlib.util, importlib.machinery, sys, collections, statistics as st, pickle, os
R='/home/accoleon/wowmidnight/'
l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
from lib import load, role, KEY, party
AV={1297701:'Rotten Ground tick',1247030:'Poison Spear Volley',1240280:'Pulverize',1235635:'Raging Squall impact',1235641:'Raging Squall',1309947:'Harsh Winter',1235192:'Bonespike Slam',1242887:'Echoing Maul',1247366:'Earthquake',1235795:'Shattering Frostspike',1255577:'Spectral Slash',1243408:'Echoing Fury'}
def gaps(ts):
    g=[b-a for a,b in zip(ts,ts[1:])]; m=st.median([x for x in g if x>150]); run=[x for x in g if x<=10000]
    return 100*sum(x-m for x in run if x>1.6*m)/sum(run), m
H=collections.defaultdict(dict); U={}
SPEC={'Blood':'tank','Holy':'healer','Arms':'arms','Elemental':'ele','Subtlety':'sub'}
cache=mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')
for run in ('26968381','22980036'):
    ref=mc.resolve_ref(run,cache); pl=ref.players()
    c=collections.Counter(); d=collections.Counter(); tot=0
    for e in ref.events('DamageTaken','Friendlies',check=False):
        if e['type']!='damage': continue
        a=e.get('amount',0)+e.get('absorbed',0); tot+=a
        if e.get('abilityGameID') in AV: c[e['abilityGameID']]+=1; d[e['abilityGameID']]+=a
    H[run]={k:(c[k],d[k]/1e6) for k in AV}; H[run]['all']=(0,tot/1e6)
    w=collections.defaultdict(list)
    try:
        for e in ref.events('DamageDone','Friendlies',check=False):
            if e.get('abilityGameID')==1 and e['type']=='damage' and e['sourceID'] in pl: w[pl[e['sourceID']]['spec']].append(e['timestamp'])
    except SystemExit as x: print(run,'damage done:',x)
    except Exception as x: print(run,'damage done:',type(x).__name__,str(x)[:150])
    U[run]={next((r for k,r in SPEC.items() if k in sp),sp):gaps(sorted(v)) for sp,v in w.items() if len(v)>100}
D=load()
for lv in ('20','24'):
    c=collections.Counter(); d=collections.Counter(); tot=0
    for t,g,ty,p,x,y in D['taken']:
        if 95<=g<=134 and KEY[party(g)].endswith(lv):
            a=p['health_removed']+p['absorbed']; tot+=a
            if p['spell'] in AV: c[p['spell']]+=1; d[p['spell']]+=a
    H['ours +'+lv]={k:(c[k]/4,d[k]/4e6) for k in AV}; H['ours +'+lv]['all']=(0,tot/4e6)
w=collections.defaultdict(list)
for t,g,h,o in D['white']: w[g].append(t)
O=collections.defaultdict(list)
for g,v in w.items():
    if 95<=g<=134 and len(v)>100: O[role(g)].append(gaps(sorted(v))[0])
print('%-24s'%'hits / M a key',*['%18s'%k for k in H])
for k in list(AV)+['all']: print('%-24s'%AV.get(k,'all damage taken'),*['%8.1f / %6.2f  '%H[r][k] for r in H])
print('swing time lost to gaps over 1.6 of the median swing, % (gaps past 10 s left out):')
for r in ('tank','healer','arms','sub'): print('  %-7s logs %s | ours %.1f (%.1f to %.1f)'%(r,' '.join('%.1f'%U[x][r][0] if r in U[x] else '-' for x in U),st.mean(O[r]),min(O[r]),max(O[r])) if O[r] else r)
