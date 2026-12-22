"""ext.py OUT.pkl DB:RUN[:SUFFIXES] | OUT.pkl ref - one fight form for both sides.
{label: dict(level, T0, end (The Hoardmonger's first strike, or None), dmg [(s, spec, uid, amount, boss, spell)], taken [(s, spec, uid, amount)],
 kill {uid: s}, pos {spec: [(s, x, y)]}, npos {uid: [(s, x, y, hp)]} (reference), pack [(s, tank xy, [(entry, x, y)])] (ours), entry {uid: entry}, rows [(s, spec, kind, payload)],
 dead {spec: [(from, to)]})}; s = seconds from the key's start."""
import sys,json,pickle,sqlite3,collections as C,math
SP={11:'Feral',4:'Outlaw',1:'Arms',10:'Brewmaster',7:'Restoration'}
BOSS={241812,244100,244759,246404,246409,244889}
KEEP="('avoid','shelter','owner','encounter','spacing','target','pull','gate','assist','lead','rotation','death','follow','way','controller','hold','run','facing','cooldown','knockback','wave')"
DROP={'rotation.cast_verified','rotation.cast_unverified','pull.capacity','facing.melee_side_facing','facing.cone','facing.pack_turn','facing.controller_end','controller.defensive_hit','encounter.arena_in','encounter.arena_walk_in'}
def ours(db,run,sfx=None):
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); B={g:(n,SP.get(k)) for g,n,k in c.execute('select guid,name,class from bot')}
    out={}
    for s in sorted({n[-2:] for n,_ in B.values() if n.startswith('Viadok')}):
        if sfx and s not in sfx: continue
        M={g:k for g,(n,k) in B.items() if n[-2:]==s and k}; q=','.join(map(str,M))
        t0=None
        for t,p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and type='keystone' order by t",(run,)):
            d=json.loads(p)
            if d.get('result')=='running': t0=t-(d.get('elapsed_ms') or 0); lv=d['level']; break
        if t0 is None: continue
        P=dict(level=lv,T0=t0,dmg=[],taken=[],kill={},pos=C.defaultdict(list),pack=[],entry={},rows=[],dead=C.defaultdict(list),end=None)
        dd={}
        for t,g,f,y,x,yy,p in c.execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and guid in ({q}) and t>=? order by t,id",(run,t0)):
            S=(t-t0)/1000; k=M[g]; K=f+'.'+y
            if x is not None:
                v=P['pos'][k]
                if not v or S-v[-1][0]>=.2: v.append((round(S,2),x,yy))
            if K in('damage.done','damage.pet_done'):
                d=json.loads(p); e=d.get('target_entry')
                if not e or not d.get('amount'): continue
                u=d['target_guid'][-10:]; P['entry'][u]=e; P['dmg'].append((S,k,u,d['amount'],e in BOSS,d.get('spell') or 0))
                if d.get('killed'): P['kill'].setdefault(u,S)
                if e==241812 and P['end'] is None: P['end']=S
            elif K=='damage.taken':
                d=json.loads(p); e=d.get('source_entry')
                if e: u=d['source_guid'][-10:]; P['entry'][u]=e; P['taken'].append((S,k,u,d.get('health_removed') or 0,d.get('kind'),d.get('spell')))
            elif K=='pull.stand_pack':
                d=json.loads(p); P['pack'].append((S,(d['tank_x'],d['tank_y']),[(int(a[0]),float(a[1]),float(a[2])) for a in (z.split(':') for z in d['units'].split(';') if z)],d['tank_moving'],d['step'],d['lane_src'],d['stand']))
            elif K=='pull.kill': d=json.loads(p); P['kill'].setdefault(d['guid'][-10:],S)
            elif K=='death.died': dd[k]=S; P['rows'].append((S,k,K,json.loads(p)))
            elif K=='death.revived' and k in dd: P['dead'][k].append((dd.pop(k),S))
            elif K not in DROP and f in ('avoid','shelter','owner','encounter','spacing','target','pull','gate','assist','lead','rotation','follow','way','controller','hold','run','knockback','step'): P['rows'].append((S,k,K,json.loads(p)))
        for k,a in dd.items(): P['dead'][k].append((a,1e9))
        P['pos']=dict(P['pos']); P['dead']=dict(P['dead']); out[s]=P; print(s,lv,len(P['dmg']),len(P['taken']),len(P['kill']),P['end'],len(P['pack']),flush=True)
    return out
def ref(sel='26582959'):
    import importlib.util,importlib.machinery
    l=importlib.machinery.SourceFileLoader('mpc','/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mpc',l)); sys.modules['mpc']=m; l.exec_module(m)
    r=m.resolve_ref(sel,m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')); pl=r.players(); ow=r.owner(); act=r.master()[0]
    sp=lambda i: pl[ow.get(i,i)]['spec'].split('-')[1] if ow.get(i,i) in pl else None
    print(r.coverage()); P=dict(level=24,T0=0,dmg=[],taken=[],kill={},pos={},npos={},pack=[],entry={},rows=[],dead=C.defaultdict(list),end=None)
    npc=lambda i: act.get(i,{}).get('type')=='NPC' and not act[i].get('petOwner')
    uid=lambda i,n: f'{i}.{n or 0}'
    for e in r.events('DamageDone','Friendlies',check=False):
        if e['type']!='damage' or not npc(e.get('targetID')) or not sp(e.get('sourceID')): continue
        a=e.get('amount',0)+e.get('absorbed',0)
        if a<=0: continue
        S=r.fs(e['timestamp']); u=uid(e['targetID'],e.get('targetInstance')); g=act[e['targetID']].get('gameID'); P['entry'][u]=g
        P['dmg'].append((S,sp(e['sourceID']),u,a,g in BOSS,e['abilityGameID']))
        if e.get('overkill') is not None and e.get('overkill')>0 or e.get('hitPoints')==0 and e.get('resourceActor')==2: P['kill'][u]=S
        if g==241812 and P['end'] is None: P['end']=S
    for h in('DamageTaken',):
        for e in r.events(h,'Friendlies',check=False):
            if e['type']=='damage' and npc(e.get('sourceID')) and e.get('targetID') in pl:
                u=uid(e['sourceID'],e.get('sourceInstance')); P['entry'][u]=act[e['sourceID']].get('gameID'); P['taken'].append((r.fs(e['timestamp']),sp(e['targetID']),u,e.get('amount',0),'melee' if e['abilityGameID']==1 else 'spell',e['abilityGameID']))
    for e in r.events('Deaths','Enemies',check=False): P['kill'][uid(e['targetID'],e.get('targetInstance'))]=r.fs(e['timestamp'])
    for e in r.events('Deaths','Friendlies',check=False):
        if e.get('targetID') in pl: P['dead'][sp(e['targetID'])].append((r.fs(e['timestamp']),r.fs(e['timestamp'])+15))
    for k,v in r.positions().items():
        i=int(k.split('.')[0])
        if i in pl: P['pos'][sp(i)]=[(a[0],a[1],a[2]) for a in v]
        elif npc(i): P['npos'][k]=[(a[0],a[1],a[2],a[4]) for a in v]; P['entry'].setdefault(k,act[i].get('gameID'))
    P['dead']=dict(P['dead']); print(len(P['dmg']),len(P['taken']),len(P['kill']),P['end'],len(P['npos']))
    return {'ref':P}
if __name__=='__main__':
    a=sys.argv[2]
    if a=='ref': o=ref(*sys.argv[3:])
    else: p=a.split(':'); o=ours(p[0],int(p[1]),set(p[2].split(',')) if len(p)>2 else None)
    pickle.dump(o,open(sys.argv[1],'wb'))
