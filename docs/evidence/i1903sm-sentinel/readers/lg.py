import importlib.machinery, importlib.util, sys, bisect, collections as C, pickle, os
P="/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path[:0]=["/home/accoleon/wowmidnight/tools/lib",P]
_l=importlib.machinery.SourceFileLoader("mc",P+"/mplus-compare"); mc=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",_l)); sys.modules['mc']=mc; _l.exec_module(mc)
cache=mc.WclCache(mc.runtime_root()/"cache"/"warcraftlogs")
RUNS={24460440:20,23320902:20,24953478:20,23351536:20,22537757:20,27648502:20,27677950:20,22980036:21,27700909:22,27681167:23,26968381:24,26019547:24,26582959:24,26976463:24,27177711:24,27217303:24,27263458:24,27596246:25}
D=os.path.dirname(os.path.abspath(__file__))
def load(run):
    f=f'{D}/log-{run}.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    R=mc.resolve_ref(str(run),cache); pl=R.players(); act,ab=R.master()
    o=dict(run=run,pl=pl,act=act,ab=ab,rec=R.record,ev={})
    for typ,h in (('Casts','Friendlies'),('Casts','Enemies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Buffs','Friendlies'),('Debuffs','Friendlies'),('Interrupts','Friendlies'),('Deaths','Friendlies'),('DamageDone','Friendlies'),('Dispels','Friendlies'),('Summons','Enemies')):
        try: o['ev'][typ+h]=R.events(typ,h,check=False)
        except (Exception,SystemExit) as x: o['ev'][typ+h]=[]; print(run,typ,h,repr(x)[:120])
    for v in o['ev'].values():
        for e in v: e['s']=(e['timestamp']-R.start_ms)/1000
    o['lead']=R.lead_s
    pickle.dump(o,open(f,'wb')); return o
if __name__=='__main__':
    for r in RUNS:
        try: o=load(r)
        except (Exception,SystemExit) as x: print(r,'NO',repr(x)[:200]); continue
        print(r,o['rec'].get('level'),{k:len(v) for k,v in o['ev'].items()},[ (p.get('boss')) for p in o['rec']['pulls'] if p.get('boss')])
    print(list(o['pl'].items())[:1]); print(o['rec'].keys()); print([p for p in o['rec']['pulls'] if p.get('boss')][0])
    for k,v in o['ev'].items(): print(k,v[len(v)//2] if v else None)
