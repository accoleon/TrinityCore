import sys,types,importlib.util,importlib.machinery,json,glob,collections as C,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'
sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); out=[]
BOSS={3207:241812,3208:244100,3209:246404}
for rid in('23351536','24460440','24953478','23320902','26968381'):
    r=mc.resolve_ref(rid,cache); act,ab=r.master(); pl=r.players()
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a,a))
    ev=r.events('Interrupts','Friendlies',check=False); print('##',rid,len(ev))
    for e in ev:
        t=r.fs(e['timestamp'])
        if 480<t<900: print(f"  {t:.0f} {pl.get(e['sourceID'],{}).get('spec')} {nm(e.get('abilityGameID'))} -> {act.get(e['targetID'],{}).get('name')} stops {nm(e.get('extraAbilityGameID'))} {e.get('extraAbilityGameID')}")
