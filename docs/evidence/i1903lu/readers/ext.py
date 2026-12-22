"""ext.py DB RUN OUT.pkl: per party, rows seconds from the keystone's start."""
import sqlite3,json,sys,pickle,collections as C
db,run,out=sys.argv[1],int(sys.argv[2]),sys.argv[3]
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
bots={g:(n,k) for g,n,k in c.execute('select guid,name,class from bot')}
start={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(run,)):
    d=json.loads(p)
    if d['result']=='running' and g in bots: start.setdefault(bots[g][0][-2:],(t,d['level'],d['instance_id']))
P={s:dict(party=s,t0=t,level=l,inst=i,names={g:n for g,(n,k) in bots.items() if n[-2:]==s},cls={g:k for g,(n,k) in bots.items() if n[-2:]==s},taken=[],heal=[],cast=[],died=[],res=[],bar=[],aura=[],don=C.defaultdict(list),dfb=[],use=[],hit=[],pos=C.defaultdict(list),chain=[],lead=[]) for s,(t,l,i) in start.items()}
byinst={p['inst']:p for p in P.values()}
low=lambda s:int(s.split('-')[-1],16) if s.startswith(('Creature','Vehicle')) else 0
q=c.execute("""select t,guid,feature,type,payload,x,y from event where run_id=? and ((feature='damage' and type in ('taken','done','white','pet_white')) or (feature='heal' and type='done') or (feature='rotation' and type in('cast_verified','cast_unverified','defensive_order')) or (feature='cooldown' and type='cast') or (feature='death' and type in ('died','revived')) or (feature='timeline' and type in ('enemy_cast','enemy_cast_begin','defensive','group_cooldown','external')) or (feature='metrics' and type='aura') or (feature='consumable' and type='used') or (feature='controller' and type='defensive_hit') or (feature='pull' and type in ('pull','leftover','chain'))) order by t,id""",(run,))
for t,g,f,y,p,x,yy in q:
    d=json.loads(p)
    r=P.get(bots[g][0][-2:]) if g in bots else byinst.get(d.get('instance_id') if 'instance_id' in d else (d.get('member') or '')[-2:]) 
    if r is None or t<r['t0']: continue
    s=(t-r['t0'])/1e3
    if x and g in bots: r['pos'][g].append((s,x,yy))
    if f=='damage':
        if y=='taken': r['taken'].append((s,g,d['source_entry'],low(d['source_guid']),d['spell'],d['health_removed'],d['absorbed'],d['original'],d['hp'],d['max_hp'],d['killed'],d['kind'],d.get('taken_auras',''),d.get('vers_dr'),d.get('absorbs')))
        elif d.get('target_entry'): r['don'][(d['target_entry'],low(d.get('target_guid') or ''))].append((s,g,d.get('spell',0),d.get('amount',d.get('damage',0)),d.get('killed'),bool(d.get('source'))))
    elif f=='heal': r['heal'].append((s,g,d['target'],d['spell'],d['effective'],d['overheal'],d['absorbed'],d['target_hp'],d['target_max_hp']))
    elif f=='rotation' and y!='defensive_order': r['cast'].append((s,g,d.get('spell'),d.get('target',''),y))
    elif f=='cooldown': r['cast'].append((s,g,d.get('spell'),'','cooldown'))
    elif f=='death': r['died'].append((s,g,y,d.get('killer_entry')))
    elif f=='timeline' and y.startswith('enemy'): r['bar'].append((s,d['caster_entry'],d['caster_guid'],d['spell'],y=='enemy_cast_begin',d['caster_x'],d['caster_y'],d.get('victim'),d.get('nearest_yd')) if y=='enemy_cast_begin' else (s,d['caster_entry'],d['caster_guid'],d['spell'],False,0,0,None,None))
    elif f=='metrics': r['aura'].append((s,g,d['what'],d['spell'],d['caster'],d.get('stacks')))
    elif f=='consumable': r['use'].append((s,g,d['category'],d['spell']))
    elif f=='pull': r['chain'].append((s,y,d))
    else: r['dfb'].append((s,g,y,d))
for r in P.values(): r['don']=dict(r['don']); r['pos']=dict(r['pos']); print(r['party'],r['level'],r['inst'],len(r['taken']),len([x for x in r['died'] if x[2]=='died']))
pickle.dump(list(P.values()),open(out,'wb'))
