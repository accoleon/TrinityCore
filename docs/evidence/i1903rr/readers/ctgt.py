"""ctgt.py: every player cast of both logs with a creature as target: [(t, spec, spell, 'id.instance', entry)] into ctgt.pkl"""
import sys,importlib.machinery,importlib.util,pickle,collections as C
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); O={}
for rid in('26968381','22980036'):
    r=mpc.resolve_ref(rid,cache); pl=r.players(); act,names=r.master(); out=[]
    for e in r.events('Casts'):
        if e.get('sourceID') in pl and e.get('type')=='cast' and act.get(e.get('targetID'),{}).get('gameID'):
            out.append((r.fs(e['timestamp'])-7.1,pl[e['sourceID']]['spec'].split('-')[1],e['abilityGameID'],f"{e['targetID']}.{e.get('targetInstance',0)}",act[e['targetID']]['gameID']))
    O[rid]=out; c=C.Counter((x[1],x[2],names.get(x[2]) if hasattr(names,'get') else '') for x in out); print(rid,len(out),c.most_common(45))
    # buffs on enemies: Mother's Wrath
    try:
        b=[(r.fs(e['timestamp'])-7.1,e['type'],f"{e['targetID']}.{e.get('targetInstance',0)}",e.get('stack'),act.get(e['targetID'],{}).get('gameID'),e.get('sourceID')) for e in r.events('Buffs') if e.get('abilityGameID')==1238053]; print('MW buffs',len(b),b[:6])
        O[rid+'mw']=b
    except Exception as x: print('buffs',x)
pickle.dump(O,open('ctgt.pkl','wb'))
