import sys,importlib.machinery,importlib.util,json,collections as C,statistics as st,sqlite3,os
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); A,B=1295,1398

# attack power on casts beside the Arcanoweave Insight applications on each member
B=C.defaultdict(list)
for a,b in((0,215.5),(909,1146),(1414,1646)):
    for e in r.events('Buffs','Friendlies',a,b):
        if e['abilityGameID']==1229746: B[e['targetID']].append((r.fs(e['timestamp']),e['type'],e.get('sourceID'),e.get('stack')))
for a in(4,5,2):
    print(a,len(B[a]),[(round(t,1),y[:7],s,k) for t,y,s,k in B[a][:14]])
    ap=[]
    for z in range(909,1140,30):
        for e in r.events('Casts','Friendlies',z,z+30):
            if e.get('sourceID')==a and e.get('attackPower'): ap.append((round(r.fs(e['timestamp']),1),e['attackPower']))
    o=[]
    for t,x in ap:
        if not o or o[-1][1]!=x: o.append((t,x))
    print('  ap',o[:26]); print('  ins',[(round(t,1),y[:7],s) for t,y,s,k in B[a] if 909<t<1000])
