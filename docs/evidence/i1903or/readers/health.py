# health.py LOGSIDE? NAME=archive ...: route log-24460440 (or --route R), seconds 40 to 90 or the tank's first death of the party: the paladin's healing with its absorbs, its casts a minute, its mana
import sqlite3,json,sys,collections as C
SP={19750:'FoL',82326:'HL',85673:'WoG',415091:'SotR',20473:'HS',275773:'J',1241413:'HoW',432472:'Arm',432459:'Arm',633:'LoH',85222:'LoD',4987:'Cl'}
PALABS={432496:'HB',432607:'HB',1244893:'BoS',1245369:'BoS',1241866:'GR',1239002:'LB'}
A,B=40,90
for arg in sys.argv[1:]:
    n,db=arg.split('=',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; un=dict(d.execute('select id,name from unit'))
    for route,ref in((r,r) for r, in d.execute("select distinct route from keystone_run where run_id=? order by 1",(run,)).fetchall()):
        heal=C.Counter(); ab=C.Counter(); K=C.Counter(); sec=0; dm=C.Counter(); own=C.Counter(); mana=[]; beac=C.defaultdict(lambda:[0,0,0]); nk=0; tkd=0; per=[]; asp=C.Counter()
        for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=? order by 2',(run,route)).fetchall():
            M={g:(s,nm) for g,s,nm in d.execute('select guid,spec,name from keystone_member where keystone_run=?',(ki,))}; h=[g for g in M if M[g][0]==65]
            if not h: continue
            h=h[0]; tk=next(g for g in M if M[g][0] in(268,250,104,66,73,581)); nk+=1; by={v[1]:g for g,v in M.items()}
            dead=d.execute('select min(t) from damage_taken where run_id=? and guid in(%s) and killed=1 and t>?'%','.join(map(str,M)),(run,st)).fetchone()[0]
            td=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,tk,st,st+130000)).fetchone()[0]; tkd+=bool(td)
            b=min(dead or 1e15,st+B*1000); a=st+A*1000; sec+=(b-a)/1000; k0=heal['tank'],heal['other'],ab['tank'],ab['other']
            for ta,sp,am,ef in d.execute('select target,spell,sum(amount),sum(effective) from heal_done where run_id=? and guid=? and t between ? and ? group by 1,2',(run,h,a,b)):
                g=by.get(un.get(ta)); 
                if g is None: continue
                heal['tank' if g==tk else 'other']+=ef or 0
                if sp==53652: x=beac[M[g][0]]; x[0]+=1; x[1]+=ef; x[2]+=am
                if sp in SP: own[SP[sp],0]+=am or 0; own[SP[sp],1]+=ef or 0
            for g in M:
                dm['tank' if g==tk else M[g][0]]+=d.execute('select sum(health_removed) from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,a,b)).fetchone()[0] or 0
                for p, in d.execute("select absorbs from damage_taken where run_id=? and guid=? and t between ? and ? and absorbs<>''",(run,g,a,b)):
                    for q in p.split(','):
                        s,v=q.split(':')[:2]
                        if int(s) in PALABS or int(s) in(1287770,): ab['tank' if g==tk else 'other']+=int(v); asp[int(s)]+=int(v)
            last=None
            for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('blow_heal','cast_verified','cast_unverified') order by t",(run,h,a,b+400)):
                j=json.loads(p); s=SP.get(j.get('spell'))
                if not s or (ty=='blow_heal' and j.get('what') not in('cast','tank_first')): continue
                K[s]+=1
            m=d.execute("select json_extract(payload,'$.power_before') from event_row where run_id=? and guid=? and type like 'cast_%verified' and json_extract(payload,'$.power_before')>5000 and t between ? and ? order by t desc limit 1",(run,h,st+100000,st+130000)).fetchone()
            if m and not (dead and dead<st+130000): mana.append(round(100*m[0]/250000))
            per.append((inst,round((td-st)/1000) if td else None,round((sum(heal.values())+sum(ab.values())-sum(k0))/(b-a))))
        if not nk: continue
        f=1e3*sec; print(n,route,'keys',nk,'tank dead',tkd,'s',round(sec)); print('   healing k/s: heals',{k:round(v/f) for k,v in heal.items()},'absorbs',{k:round(v/f) for k,v in ab.items()},'both: all',round((sum(heal.values())+sum(ab.values()))/f),'tank',round((heal['tank']+ab['tank'])/f),'| damage to health',{k:round(v/f) for k,v in dm.items()},'absorb spells',{k:round(v/f) for k,v in asp.items()})
        print('   casts/min',{k:round(60*v/sec,1) for k,v in K.most_common()}); print('   overheal',{s:round(1-own[s,1]/own[s,0],2) for s in('FoL','HL','WoG','LoH') if own[s,0]},'beacon',{k:(v[0],round(1-v[1]/max(1,v[2]),2)) for k,v in beac.items()}); print('   mana at the end',sorted(mana),'| key, tank dead, k/s',per)
