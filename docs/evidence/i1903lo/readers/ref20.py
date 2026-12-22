import sys,importlib.machinery,importlib.util,json,collections as C
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'))
A=float(sys.argv[1]); PRE=float(sys.argv[2]); W=float(sys.argv[3]); SRC=int(sys.argv[4]) if len(sys.argv)>4 else 4
def nm(i):
    try: return r.ability(i)
    except Exception: return ''
ev=[]
dm=[(r.fs(e['timestamp'])-A,e) for e in r.events('DamageDone','Friendlies',A-PRE,A+W) if e.get('sourceID')==SRC and e['type']=='damage']
for e in r.events('Casts','Friendlies',A-PRE,A+W):
    if e.get('sourceID')!=SRC or e['type']!='cast': continue
    cr=[(x.get('type'),x.get('amount'),x.get('max'),x.get('cost')) for x in e.get('classResources') or []]
    ev.append((r.fs(e['timestamp'])-A,'CAST',e['abilityGameID'],e.get('targetID'),cr))
bf=[]
for kind in ('Buffs','Debuffs'):
    try: bf+= [(r.fs(e['timestamp'])-A,kind,e) for e in r.events(kind,'Friendlies' if kind=='Buffs' else 'Enemies',A-PRE,A+W) if e.get('sourceID')==SRC]
    except Exception as x: print(kind,x)
for t,k,e in bf:
    if e.get('targetID')==SRC or k=='Debuffs': ev.append((t,'  '+e['type'],e['abilityGameID'],e.get('targetID'),e.get('stack')))
for t,e in dm: ev.append((t,'    dmg',e['abilityGameID'],e['targetID'],('CRIT ' if e.get('hitType')==2 else '')+str(e['amount']+e.get('absorbed',0))))
for x in sorted(ev,key=lambda x:x[0]): print(f"{x[0]:7.2f} {x[1]:20s} {x[2]} {nm(x[2])} ->{x[3]} {x[4]}")
if dm: print(json.dumps(dm[0][1])[:1500])
