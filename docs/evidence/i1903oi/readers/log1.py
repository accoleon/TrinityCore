# every event with a place of one logged run's first gather: per member the places by second
import importlib.util,importlib.machinery,sys,json,pickle,collections as C
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']; rid=sys.argv[1]; sys.argv=['x']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
r=mc.resolve_ref(rid,mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); act,ab=r.master(); ow=r.owner()
nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q)) or str(q)
print({g:p['spec'] for g,p in pl.items()})
out=[]
for typ in ('Casts','DamageTaken','Healing','DamageDone','Resources','Buffs','Debuffs','Summons','CombatantInfo','Deaths'):
  for who in ('Friendlies','Enemies'):
    try: ev=r.events(typ,who,check=False)
    except BaseException as x: print(typ,who,'-',str(x)[:120]); continue
    n=0;m=0
    for e in ev:
        t=r.fs(e['timestamp'])
        if t>130: continue
        n+=1
        res=e.get('resourceActor'); a=e.get('sourceID') if res in(1,None) else e.get('targetID')
        out.append((t,typ,who,e.get('type'),e.get('sourceID'),e.get('targetID'),nm(e.get('abilityGameID')),e.get('abilityGameID'),e.get('x'),e.get('y'),res,a,e.get('targetInstance'),e.get('sourceInstance')))
        m+= 'x' in e
    print(typ,who,n,'with place',m)
out.sort(key=lambda z:z[0]); pickle.dump(dict(pl=pl,ow=ow,ev=out,act=act),open(f'log-{rid}.pkl','wb'))
