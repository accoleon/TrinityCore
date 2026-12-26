"""Our keys and the logs as one shape. log(run) and keys(db) give dicts: label, route, tank, healer, members {g:(name, spec, role)}, from, to (key seconds:
The Hoardmonger's death to Sentinel of Winter's first blow), casts [(t,g,spell,target)], taken [(t,g,unit,entry,spell,amount,absorbed,unmitigated,hp,maxhp,killed)],
enemy [(t,'begin'|'cast',spell,unit,entry,target)], stops [(t,g,kick,unit,spell)], dead [(t,g)], pos {g|unit: [(t,x,y,hp,maxhp)]}, dealt [(t,g,unit,entry,spell,amount)], unit {unit: (entry,name)}."""
import importlib.machinery,importlib.util,sys,json,sqlite3,collections as C,pickle,os,bisect
R='/home/accoleon/wowmidnight/';sys.path[:0]=[R+'tools/lib',R+'tools/mplus-compare']
W='/home/accoleon/wowmidnight-runtime/i1903wk-work/'
LOGS={'23320902':(431,864),'24460440':(465,901),'23351536':(465,865)}
def MC():
    l=importlib.machinery.SourceFileLoader('mc',R+'tools/mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m);return m
def log(run,lo=None,hi=None):
    p=W+f'log-{run}.pkl'
    if os.path.exists(p):
        S=pickle.load(open(p,'rb'));first={}
        for r in S['dealt']:
            if r[3]==241869: first.setdefault(r[2],r[0])
        S['from']=max(first.values())-3   # the ridge's Avatar, not the one of the snow field before it
        return S
    m=MC();r=m.resolve_ref(run,m.WclCache(__import__('pathlib').Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')))
    A,ab=r.master();pl=r.players();ow=r.owner();lo,hi=(lo,hi) if lo is not None else LOGS[run]
    ent=lambda a:A.get(a,{}).get('gameID') or 0
    k=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}"
    ev=lambda d,h:r.events(d,h,lo-15,hi+5,check=False)
    U={}
    def u(e,w):
        q=k(e,w);U.setdefault(q,(ent(e.get(w+'ID')),A.get(e.get(w+'ID'),{}).get('name')));return q
    S=dict(label='log '+run,route=run,**{'from':lo,'to':hi},members={g:(p['name'],p['spec'],p['role']) for g,p in pl.items()},names=ab)
    S['tank']=next(g for g,p in pl.items() if p['role']=='tank');S['healer']=next(g for g,p in pl.items() if p['role']=='healer')
    S['casts']=[(r.fs(e['timestamp']),e['sourceID'],e['abilityGameID'],k(e,'target') if e.get('targetID') not in pl else e['targetID']) for e in ev('Casts','Friendlies') if e['type']=='cast' and e.get('sourceID') in pl]
    S['taken']=[(r.fs(e['timestamp']),e['targetID'],u(e,'source'),ent(e.get('sourceID')),0 if e['abilityGameID']==1 else e['abilityGameID'],e.get('amount',0),e.get('absorbed',0) or 0,e.get('unmitigatedAmount',0) or 0,e.get('hitPoints'),e.get('maxHitPoints'),bool(e.get('overkill'))) for e in ev('DamageTaken','Friendlies') if e['type']=='damage' and e.get('targetID') in pl]
    S['enemy']=[(r.fs(e['timestamp']),'begin' if e['type']=='begincast' else 'cast',e['abilityGameID'],u(e,'source'),ent(e.get('sourceID')),e.get('targetID')) for e in ev('Casts','Enemies') if e['type'] in('begincast','cast')]
    S['stops']=[(r.fs(e['timestamp']),ow.get(e['sourceID'],e['sourceID']),e['abilityGameID'],u(e,'target'),e.get('extraAbilityGameID')) for e in ev('Interrupts','Friendlies') if e['type']=='interrupt']
    S['dead']=[(r.fs(e['timestamp']),e['targetID']) for e in ev('Deaths','Friendlies') if e['type']=='death' and e.get('targetID') in pl]
    S['cc']=[(r.fs(e['timestamp']),ow.get(e.get('sourceID'),e.get('sourceID')),e['abilityGameID'],u(e,'target')) for e in ev('Debuffs','Enemies') if e['type'] in('applydebuff','refreshdebuff') and e.get('targetID')]
    S['dealt']=[(r.fs(e['timestamp']),ow.get(e['sourceID'],e['sourceID']),u(e,'target'),ent(e.get('targetID')),e['abilityGameID'],(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in ev('DamageDone','Friendlies') if e['type']=='damage' and ow.get(e.get('sourceID'),e.get('sourceID')) in pl]
    P=C.defaultdict(list)
    for q,v in r.positions().items():
        a=int(q.split('.')[0]);P[a if a in pl else q]=[(x[0],x[2],-x[1],x[4],x[5]) for x in v if lo-15<=x[0]<=hi+5]
    S['pos']=dict(P);S['unit']=U
    pickle.dump(S,open(p,'wb'));return S
def keys(db,want=None,force=False):
    p=W+f'keys-{db}.pkl'
    if os.path.exists(p) and not force: L=pickle.load(open(p,'rb'));return [x for x in L if not want or want in x['route']]
    c=sqlite3.connect(f'file:{W+db+"/"+db+".sqlite"}?mode=ro',uri=True)
    unit={i:(g,e,n) for i,g,e,n in c.execute('select id,guid,entry,name from unit')}
    Rn=int(os.environ.get('RUN') or c.execute('select max(run_id) from keystone_run').fetchone()[0]);L=[]
    for kid,ins,s,rt,end,ran in c.execute('select id,instance_id,started_ms,route,ended_ms,result from keystone_run where run_id=? order by id',(Rn,)).fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))};G=','.join(map(str,M))
        enc=c.execute('select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms',(Rn,ins,s)).fetchall()
        h=[e for e in enc if 'Hoardmonger' in e[0] and e[3]=='kill'];w=[e for e in enc if 'Sentinel' in e[0]]
        lo=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and begin_x between 4455 and 4540 and begin_y between -5432 and -5285 and not (begin_y<-5400 and unit in (select id from unit where entry=241876))',(Rn,ins,s)).fetchone()[0]
        if lo is None: continue
        w=[e for e in w if e[1]>lo];hi=w[0][1] if w else (end or c.execute('select max(t) from member_sample where instance_id=? and run_id=?',(ins,Rn)).fetchone()[0] or s)
        T=lambda t:(t-s)/1000;a,b=lo-5000,hi+5000;low={v[0]:v for v in unit.values()}
        S=dict(label=next(iter(M.values()))[0][-2:],route=rt or '',**{'from':T(lo),'to':T(hi)},boss=bool(w),killed=bool(h),members=M,start=s,instance=ins,run=Rn,names={})
        S['tank']=next(g for g in M if M[g][2]=='tank');S['healer']=next(g for g in M if M[g][2]=='healer')
        byname={unit[i][2]:i for i in unit}
        S['taken']=[(T(t),g,sr,unit.get(sr,(0,0))[1],sp,rem,ab,o,hp,mh,bool(kl)) for t,g,sr,sp,rem,ab,o,hp,mh,kl in c.execute(f'select t,guid,source,spell,health_removed,absorbed,original,hp,max_hp,killed from damage_taken where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,a,b))]
        S['dealt']=[(T(t),g,tg,unit.get(tg,(0,0))[1],sp,am) for t,g,tg,sp,am in c.execute(f'select t,guid,target,spell,amount+coalesce(absorbed,0) from damage_done where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,a,b))]
        S['pos']=C.defaultdict(list)
        for t,g,x,y,hp,mh in c.execute(f'select t,guid,x,y,hp,max_hp from member_sample where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,a,b)): S['pos'][g].append((T(t),x/100,y/100,hp,mh))
        S['ctarget']=C.defaultdict(list)
        for t,q,x,y,hp,mh,tg,fl,sp in c.execute('select t,unit,x,y,hp,max_hp,target,flags,spell from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(Rn,ins,a,b)):
            S['pos'][q].append((T(t),x/100,y/100,hp,mh));S['ctarget'][q].append((T(t),tg,fl,sp))
        S['pos']=dict(S['pos']);S['ctarget']=dict(S['ctarget']);S['combat']=[(q,T(x),T(y) if y else None,z,kk) for q,x,y,z,kk in c.execute('select unit,begin_ms,end_ms,end_by,killer from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? order by begin_ms',(Rn,ins,a,b))]
        S['ev']=[(T(t),g,f,ty,json.loads(pp)) for t,g,f,ty,pp in c.execute('select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? order by t',(Rn,ins,a,b))]
        S['dead']=[(t,g) for t,g,f,ty,d in S['ev'] if f=='death' and ty=='died' and g in M]
        S['unit']={i:(e,n,g) for i,(g,e,n) in unit.items()}
        S['aura']=[(T(t),g,sp,wh,st,du,ca) for t,g,sp,wh,st,du,ca in c.execute(f'select t,guid,spell,what,stacks,duration_ms,caster from member_aura where run_id=? and guid in ({G}) and t between ? and ? order by t',(Rn,a,b))]
        L.append(S)
    pickle.dump(L,open(p,'wb'));return [x for x in L if not want or want in x['route']]
if __name__=='__main__':
    for r in LOGS:
        S=log(r);print(S['label'],S['members'],{k:len(v) for k,v in S.items() if isinstance(v,(list,dict))},S['dead'])
    for d in sys.argv[1:]:
        for S in keys(d,force=True): print(d,S['label'],S['route'],round(S['from']),round(S['to']),S['boss'],{k:len(v) for k,v in S.items() if isinstance(v,(list,dict))},[(round(t),S['members'][g][0]) for t,g in S['dead']]);
    print(C.Counter((e[2],e[3]) for e in S['ev']).most_common(90))
