"""One shape for the logs and our keys, from the key's start to The Hoardmonger's first blow. log(run) and keys(FILE.sqlite) give dicts:
label, route, level, end, members {g:(name, spec id or name, role)}, dives [(t, striker, g, stacks)], fades [(t, g)], taken [(t, g, unit, entry, spell, removed, absorbed,
unmitigated, hp, maxhp, killed)], casts [(t, g, spell, target)], pos {g|unit:[(t,x,y,hp,maxhp)]}, dead [(t,g)], unit {unit:(entry,name)}, life {striker:[first, last]},
gone {striker: second of death}. VF_WORK names the cache directory."""
import importlib.machinery,importlib.util,sys,json,sqlite3,collections as C,pickle,os,pathlib
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/';sys.path[:0]=[R+'tools/lib',R+'tools/mplus-compare']
W=os.environ.get('VF_WORK','/home/accoleon/wowmidnight-runtime/i1903vf-work')+'/pkl/'
STRIKER=(241816,245752);BOSS=241812;BLEED=1238439
RUNS=sorted(p.stem for p in pathlib.Path(R+'docs/reference/mplus/den-of-nalorakk').glob('*.json'))
def MC():
    if 'mc' in sys.modules: return sys.modules['mc']
    l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m);return m
def lives(S):
    """A Striker lives in the fight from its first blow either way to its last one (or its death)."""
    L={}
    for t,g,u,e,*_ in S['taken']+S['dealt']:
        if e in STRIKER and t<=S['end']: a=L.setdefault(u,[t,t]);a[0]=min(a[0],t);a[1]=max(a[1],t)
    for t,u,g,st in S['dives']: a=L.setdefault(u,[t,t]);a[0]=min(a[0],t);a[1]=max(a[1],t)
    S['life']=L
def log(run):
    p=W+f'log-{run}.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    m=MC();r=m.resolve_ref(run,m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')))
    A,ab=r.master();pl=r.players();ow=r.owner()
    ent=lambda a:A.get(a,{}).get('gameID') or 0
    k=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}"
    U={};fs=r.fs
    def u(e,w):
        q=k(e,w);U.setdefault(q,(ent(e.get(w+'ID')),A.get(e.get(w+'ID'),{}).get('name')));return q
    hi=700
    ev=lambda d,h:r.events(d,h,-60,hi,check=False)
    tk=ev('DamageTaken','Friendlies');dn=ev('DamageDone','Friendlies')
    boss=[fs(e['timestamp']) for e in dn if e['type']=='damage' and ent(e.get('targetID'))==BOSS]+[fs(e['timestamp']) for e in tk if ent(e.get('sourceID'))==BOSS]
    end=min(boss) if boss else 400
    meta=json.load(open(R+f'docs/reference/mplus/den-of-nalorakk/{run}.json'))
    S=dict(label='log '+run,route=run,level=meta['mythic_level'],end=end,members={g:(q['name'],q['spec'],q['role']) for g,q in pl.items()},names={i:(v.get('name') if isinstance(v,dict) else v) for i,v in ab.items()} if isinstance(ab,dict) else {})
    S['taken']=[(fs(e['timestamp']),e['targetID'],u(e,'source'),ent(e.get('sourceID')),0 if e['abilityGameID']==1 else e['abilityGameID'],e.get('amount',0),e.get('absorbed',0) or 0,e.get('unmitigatedAmount',0) or 0,e.get('hitPoints'),e.get('maxHitPoints'),bool(e.get('overkill')),bool(e.get('tick'))) for e in tk if e['type']=='damage' and e.get('targetID') in pl and fs(e['timestamp'])<end+10]
    S['dealt']=[(fs(e['timestamp']),ow.get(e['sourceID'],e['sourceID']),u(e,'target'),ent(e.get('targetID')),e['abilityGameID'],(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in dn if e['type']=='damage' and ow.get(e.get('sourceID'),e.get('sourceID')) in pl and fs(e['timestamp'])<end+10]
    S['casts']=[(fs(e['timestamp']),e['sourceID'],e['abilityGameID'],e['targetID'] if e.get('targetID') in pl else u(e,'target')) for e in ev('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in pl and fs(e['timestamp'])<end+10]
    S['ecasts']=[(fs(e['timestamp']),e['type'],u(e,'source'),ent(e.get('sourceID')),e['abilityGameID'],e.get('targetID')) for e in ev('Casts','Enemies') if e['type'] in('begincast','cast') and ent(e.get('sourceID')) in STRIKER]
    S['dives'],S['fades'],st=[],[],{}
    for e in ev('Debuffs','Friendlies'):
        if e.get('abilityGameID')!=BLEED or e.get('targetID') not in pl: continue
        t=fs(e['timestamp']);g=e['targetID']
        if e['type'] in('applydebuff','applydebuffstack','refreshdebuff'):
            if t<end: S['dives'].append((t,u(e,'source'),g,e.get('stack') or 1))
        elif e['type']=='removedebuff': S['fades'].append((t,g))
    S['dead']=[(fs(e['timestamp']),e['targetID']) for e in ev('Deaths','Friendlies') if e['type']=='death' and e.get('targetID') in pl and fs(e['timestamp'])<end]
    S['gone']={u(e,'target'):fs(e['timestamp']) for e in ev('Deaths','Enemies') if e['type']=='death' and ent(e.get('targetID')) in STRIKER}
    P=C.defaultdict(list)
    for q,v in r.positions().items():
        a=int(q.split('.')[0]);P[a if a in pl else q]=[(x[0],x[2],-x[1],x[4],x[5]) for x in v if -60<=x[0]<=end+10]
    S['pos']=dict(P);S['unit']=U;lives(S);pickle.dump(S,open(p,'wb'));return S
def keys(db):
    p=W+f'keys-{pathlib.Path(db).stem}.pkl'
    if os.path.exists(p) and os.path.getmtime(p)>os.path.getmtime(db): return pickle.load(open(p,'rb'))
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True);L=[]
    unit={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    for kid,Rn,ins,s,rt,lv,end in c.execute('select id,run_id,instance_id,started_ms,route,level,ended_ms from keystone_run order by id').fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))};G=','.join(map(str,M))
        T=lambda t:(t-s)/1000
        lim=end or c.execute('select max(t) from member_sample where instance_id=? and run_id=?',(ins,Rn)).fetchone()[0] or s
        b=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and unit in (select id from unit where entry=?)',(Rn,ins,s,BOSS)).fetchone()[0]
        hi=min(b or lim,lim)
        S=dict(label=pathlib.Path(db).stem+' '+next(iter(M.values()))[0][-2:],route=rt or '',level=lv,end=T(hi),boss=bool(b),members=M,start=s,instance=ins,run=Rn,unit=unit,names={})
        S['taken']=[(T(t),g,sr,unit.get(sr,(0,0))[0],sp or 0,rem or 0,ab or 0,o or 0,hp,mh,bool(kl),k!='melee') for t,g,sr,sp,rem,ab,o,hp,mh,kl,k in c.execute(f'select t,guid,source,spell,health_removed,absorbed,original,hp,max_hp,killed,kind from damage_taken where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,s,hi+10000))]
        S['dealt']=[(T(t),g,tg,unit.get(tg,(0,0))[0],sp,am) for t,g,tg,sp,am in c.execute(f'select t,guid,target,spell,amount+coalesce(absorbed,0) from damage_done where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,s,hi+10000))]
        S['aura']=[(T(t),g,sp,wh,st,du,ca) for t,g,sp,wh,st,du,ca in c.execute(f'select t,guid,spell,what,stacks,duration_ms,caster from member_aura where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,s,hi+10000))]
        S['dives']=[(t,ca,g,st or 1) for t,g,sp,wh,st,du,ca in S['aura'] if sp==BLEED and du and wh!=0]
        S['pos']=C.defaultdict(list)
        for t,g,x,y,hp,mh in c.execute(f'select t,guid,x,y,hp,max_hp from member_sample where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,s,hi+10000)): S['pos'][g].append((T(t),x/100,y/100,hp,mh))
        SU={i for i,(e,n) in unit.items() if e in STRIKER}
        for t,q,x,y,hp,mh in c.execute('select t,unit,x,y,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(Rn,ins,s,hi+10000)): S['pos'][f'u{q}'].append((T(t),x/100,y/100,hp,mh))
        S['pos']=dict(S['pos'])
        S['combat']=[(q,T(x),T(y) if y else None,z) for q,x,y,z in c.execute('select unit,begin_ms,end_ms,end_by from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? order by begin_ms',(Rn,ins,s,hi))]
        S['gone']={q:y for q,x,y,z in S['combat'] if q in SU and z in('died','death','killed') and y}
        S['ev']=[(T(t),g,f,ty,json.loads(pp)) for t,g,f,ty,pp in c.execute(f'select t,guid,feature,type,payload from event_row where run_id=? and (instance_id=? or guid in ({G})) and t between ? and ? order by t',(Rn,ins,s,hi))]
        S['dead']=[(t,g) for t,g,f,ty,d in S['ev'] if f=='death' and ty=='died' and g in M]
        lives(S);L.append(S)
    pickle.dump(L,open(p,'wb'));return L
if __name__=='__main__':
    for r in RUNS:
        try: S=log(r)
        except BaseException as e: print(r,'unreadable',str(e)[:120]);continue
        print(S['label'],S['level'],round(S['end']),'dives',len(S['dives']),'strikers',len(S['life']),'gone',len(S['gone']),'dead',len(S['dead']),[v[1] for v in S['members'].values()])
