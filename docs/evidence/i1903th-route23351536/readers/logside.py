"""logside.py RUN HI: the log's creatures (first blow, by whom, last blow, health track), offerings, casts and places as a pickle"""
import importlib.machinery,importlib.util,sys,pickle,collections
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/tools/mplus-compare/'
sys.path[:0]=['/home/accoleon/wowmidnight/tools/mplus-compare','/home/accoleon/wowmidnight/tools/mplus-run','/home/accoleon/wowmidnight/tools/lib']
l=importlib.machinery.SourceFileLoader('mc',R+'mplus-compare');s=importlib.util.spec_from_loader('mc',l);MC=importlib.util.module_from_spec(s);sys.modules['mc']=MC;l.exec_module(MC)
import os
cache=os.path.expanduser('~/wowmidnight-runtime/cache/warcraftlogs')
r=MC.resolve_ref(sys.argv[1],MC.WclCache(__import__('pathlib').Path(cache)))
hi=float(sys.argv[2]); P=r.players(); own=r.owner(); (actors,ab)=r.master()[:2]
off=r.lead_s if hasattr(r,'lead_s') else 0
out=dict(run=sys.argv[1],players={g:(p['name'],p['spec']) for g,p in P.items()},tank=next(iter(r.by_role('tank')),None),ab=ab)
print('lead',off, {g:p['spec'] for g,p in P.items()})
A={}
for a in (actors.values() if isinstance(actors,dict) else actors):
    A[a['id']]=(a.get('name'),a.get('gameID'))
hit=[];
for e in r.events('DamageDone','Friendlies'):
    t=r.fs(e['timestamp'])-off
    if t>hi or e['type']!='damage':continue
    src=own.get(e['sourceID'],e['sourceID'])
    hit.append((t,src,(e['targetID'],e.get('targetInstance',0)),e.get('abilityGameID'),e.get('amount',0)+e.get('absorbed',0),e.get('hitPoints') if e.get('resourceActor')==2 else None,e.get('maxHitPoints') if e.get('resourceActor')==2 else None,e.get('x') if e.get('resourceActor')==2 else None,e.get('y') if e.get('resourceActor')==2 else None))
cast=[]
for e in r.events('Casts','Friendlies'):
    t=r.fs(e['timestamp'])-off
    if t>hi:continue
    cast.append((t,e['type'],e['sourceID'],e.get('abilityGameID'),e.get('x'),e.get('y'),(e.get('targetID'),e.get('targetInstance',0)),e.get('hitPoints'),e.get('maxHitPoints')))
taken=[]
for e in r.events('DamageTaken','Friendlies'):
    t=r.fs(e['timestamp'])-off
    if t<=hi: taken.append((t,(e.get('sourceID'),e.get('sourceInstance',0)),e.get('targetID'),e.get('abilityGameID'),e.get('amount',0),e.get('unmitigatedAmount',0)))
out.update(actors=A,hit=hit,cast=cast,taken=taken)
pickle.dump(out,open(f'log{sys.argv[1]}.pkl','wb'));print(len(hit),len(cast),len(taken))
