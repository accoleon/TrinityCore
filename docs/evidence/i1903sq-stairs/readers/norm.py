"""norm.py OUT log FILE.pkl | norm.py OUT ours ARCHIVE.sqlite: the stretch from the end of Sentinel of Winter to the end of Loa Speaker Nanea of one log, or of every
key of an archive, in one form (a pickle a key): creatures (first contact, death, life, damage by member), all casts, all damage taken, heals, aura gains, positions."""
import pickle,sys,collections as C,json,sqlite3,subprocess,re
SENT,NANEA=242869,244889
def save(o,name): pickle.dump(o,open(f'{sys.argv[1]}/{name}.pkl','wb'))
if sys.argv[2]=='log':
    d=pickle.load(open(sys.argv[3],'rb')); T=d['T']; act=d['act']; pl=d['pl']; ab=d['ab']; s=lambda e:(e['timestamp']-d['zero'])/1000
    nm=lambda i:(ab[i].get('name') if isinstance(ab.get(i),dict) else ab.get(i)) or str(i)
    A=lambda i:act.get(i) or {}
    owner=lambda i: i if i in pl else A(i).get('petOwner')
    sp=lambda i: pl[i]['spec'].split('-')[1]+('' if sum(p['spec']==pl[i]['spec'] for p in pl.values())==1 else str(i))
    bosses={A(i).get('name'):A(i).get('gameID') for i in act if A(i).get('subType')=='Boss'}
    sent=next(v for k,v in bosses.items() if 'Sentinel' in k)
    dd=T['DamageDone','Friendlies']
    a=max(s(e) for e in dd if A(e.get('targetID')).get('gameID')==sent); b=max(s(e) for e in dd if A(e.get('targetID')).get('gameID')==NANEA)
    cr={}
    def c(i,n,t):
        k=(i,n or 0); x=cr.get(k)
        if not x: x=cr[k]=dict(name=A(i).get('name'),entry=A(i).get('gameID'),first=t,last=t,dead=None,maxhp=0,dmg=C.Counter(),pos=None,life=[])
        x['last']=max(x['last'],t); x['first']=min(x['first'],t); return x
    foe=lambda i: i not in pl and i is not None and i!=-1 and not A(i).get('petOwner') and A(i).get('type')!='Pet'
    done=[]
    for e in dd:
        t=s(e)
        if a+.5<t<=b+1 and foe(e.get('targetID')) and e['type']=='damage':
            x=c(e['targetID'],e.get('targetInstance'),t); am=(e.get('amount') or 0)+(e.get('absorbed') or 0); o=owner(e['sourceID'])
            if o in pl: x['dmg'][sp(o)]+=am; done.append((t,sp(o),nm(e['abilityGameID']),e['abilityGameID'],am,(e['targetID'],e.get('targetInstance') or 0),bool(e.get('tick'))))
            if e.get('resourceActor')==2 and e.get('maxHitPoints',0)>100: x['maxhp']=e['maxHitPoints']; x['pos']=x['pos'] or (e['x']/100,e['y']/100); x['life'].append((t,e['hitPoints'],e['x']/100,e['y']/100))
    taken=[];pos=C.defaultdict(list)
    for e in T['DamageTaken','Friendlies']:
        t=s(e)
        if a-5<t<=b+1 and e.get('targetID') in pl:
            if foe(e['sourceID']) and t>a+.5: c(e['sourceID'],e.get('sourceInstance'),t)
            m=e.get('maxHitPoints') or 0; ok=e.get('resourceActor')==2 and m>1000
            taken.append((t,sp(e['targetID']),nm(e['abilityGameID']),e['abilityGameID'],e.get('amount') or 0,e.get('absorbed') or 0,e.get('unmitigatedAmount') or 0,e['hitPoints'] if ok else None,m if ok else None,(e['sourceID'],e.get('sourceInstance') or 0),bool(e.get('tick'))))
            if ok: pos[sp(e['targetID'])].append((t,e['x']/100,e['y']/100,e['hitPoints'],m))
    for e in T['Deaths','Enemies']:
        k=(e['targetID'],e.get('targetInstance') or 0)
        if k in cr and s(e)>=cr[k]['first']: cr[k]['dead']=s(e)
    casts=[]
    for w in ('Friendlies','Enemies'):
        for e in T['Casts',w]:
            t=s(e)
            if a-90<t<=b+1:
                src=e['sourceID']; o=owner(src); me=src in pl
                if w=='Friendlies' and o not in pl: continue
                tgt=e.get('targetID'); 
                casts.append((t,e['type'],sp(o) if w=='Friendlies' else (A(src).get('name'),src,e.get('sourceInstance') or 0),nm(e['abilityGameID']),e['abilityGameID'],sp(tgt) if tgt in pl else A(tgt).get('name'),me))
                if me and e.get('resourceActor')==1 and e.get('maxHitPoints',0)>1000: pos[sp(src)].append((t,e['x']/100,e['y']/100,e['hitPoints'],e['maxHitPoints']))
    for v in pos.values(): v.sort()
    auras=[(s(e),e['type'],sp(e['targetID']),nm(e['abilityGameID']),e['abilityGameID'],sp(e['sourceID']) if e.get('sourceID') in pl else A(e.get('sourceID')).get('name')) for e in T['Buffs','Friendlies'] if a-60<s(e)<=b+1 and e.get('targetID') in pl]
    heals=[(s(e),sp(owner(e['sourceID'])) if owner(e.get('sourceID')) in pl else '?',nm(e['abilityGameID']),sp(e['targetID']),(e.get('amount') or 0)+(e.get('absorbed') or 0)) for e in T['Healing','Friendlies'] if a-5<s(e)<=b+1 and e.get('targetID') in pl]
    deaths=[(s(e),sp(e['targetID']),nm(e.get('killingAbilityGameID') or 0)) for e in T['Deaths','Friendlies'] if a<s(e)<=b+1 and e['targetID'] in pl]
    ref=re.search(r'(\d+)\.pkl',sys.argv[3])[1]; level=json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{ref}.json'))['mythic_level']
    save(dict(side='log',name=ref,level=level,a=a,b=b,cr=cr,taken=taken,casts=casts,auras=auras,heals=heals,deaths=deaths,pos=dict(pos),done=done,group=[p['spec'] for p in pl.values()]),'log-'+ref)
else:
    c0=sqlite3.connect(f'file:{sys.argv[3]}?mode=ro',uri=True); tag=sys.argv[4]
    SPEC={250:'Blood',65:'Holy',71:'Arms',262:'Elemental',261:'Subtlety'}
    unit={i:(n,e) for i,e,n in c0.execute('select id,entry,name from unit')}
    for kid,run,inst,start,lvl in c0.execute('select id,run_id,instance_id,started_ms,level from keystone_run').fetchall():
        mem={g:(n,SPEC.get(sx,str(sx))) for g,n,sx in c0.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,))}
        G=','.join(map(str,mem)); key=next(iter(mem.values()))[0][-2:]; s=lambda t:(t-start)/1000
        cc=c0.execute('select unit,begin_ms,end_ms,end_by,max_hp,begin_x,begin_y,boss from creature_combat where run_id=? and instance_id=? order by begin_ms',(run,inst)).fetchall()
        sd=[r[2] for r in cc if 'Sentinel of Winter'==unit[r[0]][0] and r[3]=='killed']
        a=(max(sd)-start)/1000 if sd else (cc[0][1]-start)/1000-1
        nd=[r for r in cc if unit[r[0]][1]==NANEA]
        b=(max(r[2] or 0 for r in nd)-start)/1000 if nd and max(r[2] or 0 for r in nd) else 2100
        A0,B0=start+int(a*1000),start+int(b*1000)
        cr={}
        for u,bg,en,by,mh,x,y,boss in cc:
            if bg<A0 or bg>B0: continue
            k=(u,sum(1 for z in cr if z[0]==u)); cr[k]=dict(name=unit[u][0],entry=unit[u][1],first=s(bg),last=s(en) if en else b,dead=s(en) if en and by and ('dead' in by or 'death' in by or 'die' in by or 'kill' in by) else None,by=by,maxhp=mh,dmg=C.Counter(),pos=(x,y),life=[])
        done=[]
        for t,g,sx,tg,am,ab,kind,fl in c0.execute(f'select t,guid,spell,target,amount,absorbed,kind,flags from damage_done where run_id=? and t between ? and ? and guid in ({G}) order by t',(run,A0,B0+1000)):
            if tg not in unit: continue
            v=(am or 0)+(ab or 0); done.append((s(t),mem[g][1],sx,sx,v,(tg,0),kind))
            for k in cr:
                if k[0]==tg and cr[k]['first']-1<=s(t)<=cr[k]['last']+1: cr[k]['dmg'][mem[g][1]]+=v; break
        taken=[(s(t),mem[g][1],sx or 'melee',sx,hr or 0,ab or 0,og or 0,hp,mh,(src,0),kind) for t,g,src,sx,kind,og,hr,ab,hp,mh in c0.execute(f'select t,guid,source,spell,kind,original,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and t between ? and ? and guid in ({G}) order by t',(run,A0-5000,B0+1000))]
        casts=[];rowsx=[]
        for t,g,sub,f,ty,p in c0.execute(f"select t,guid,subsystem,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({G}) order by t",(run,A0-90000,B0+1000)):
            rowsx.append((s(t),mem[g][1],f,ty,json.loads(p)))
        inst_rows=[(s(t),f,ty,json.loads(p)) for t,f,ty,p in c0.execute("select t,feature,type,payload from event_row where run_id=? and t between ? and ? and guid is null and instance_id=? order by t",(run,A0-90000,B0+1000,inst))]
        pos=C.defaultdict(list)
        for t,g,x,y,hp,mh,tg in c0.execute(f'select t,guid,x,y,hp,max_hp,target from member_sample where run_id=? and t between ? and ? and guid in ({G}) order by t',(run,A0-5000,B0+1000)): pos[mem[g][1]].append((s(t),x/100,y/100,hp,mh))
        cpos=C.defaultdict(list)
        for t,u,x,y,hp,mh in c0.execute('select t,unit,x,y,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,A0,B0)): cpos[u].append((s(t),hp,x/100,y/100))
        for k in cr: cr[k]['life']=[q for q in cpos.get(k[0],[]) if cr[k]['first']-1<=q[0]<=cr[k]['last']+1]
        auras=[(s(t),('applybuff','removebuff')[w] if w in(0,1) else w,mem[g][1],sx,sx,ca) for t,g,sx,w,ca in c0.execute(f'select t,guid,spell,what,caster from member_aura where run_id=? and t between ? and ? and guid in ({G}) order by t',(run,A0-60000,B0+1000))]
        heals=[(s(t),mem[g][1],sx,mem[tg][1] if tg in mem else tg,ef) for t,g,sx,tg,ef in c0.execute(f'select t,guid,spell,target,effective from heal_done where run_id=? and t between ? and ? and guid in ({G}) order by t',(run,A0-5000,B0+1000))]
        deaths=[(q[0],q[1],q[4].get('killer_name'),q[4]) for q in rowsx if q[2]=='death' and q[3]=='died' and q[0]>a]
        save(dict(side='ours',name=tag+key,level=lvl,a=a,b=b,cr=cr,taken=taken,rows=rowsx,inst_rows=inst_rows,auras=auras,heals=heals,deaths=deaths,pos=dict(pos),done=done,mem=mem,unit=unit,start=start,run=run,inst=inst),tag+key)
