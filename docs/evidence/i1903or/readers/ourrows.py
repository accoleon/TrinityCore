import sqlite3,json,bisect,collections as C,pickle,sys
SP={19750:'FoL',82326:'HL',85673:'WoG',415091:'SotR',20473:'HS',275773:'J',1241413:'HoW',432472:'Arm',432459:'Arm',633:'LoH',4987:'Cl',85222:'LoD',156322:'EF'}
def load(db,route=None,secs=(0,130)):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; out=[]
    for ki,inst,st,ro in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
        if route and ro!=route: continue
        M={g:(s,n,rl) for g,s,n,rl in d.execute('select guid,spec,name,role from keystone_member where keystone_run=?',(ki,))}
        h=[g for g in M if M[g][0]==65]
        if not h: continue
        h=h[0]; tk=next(g for g in M if M[g][2]=='tank' or M[g][0] in(268,104,250,66,73,581)); byname={M[g][1]:g for g in M}
        a,b=st+secs[0]*1000-5000,st+secs[1]*1000
        H=C.defaultdict(list); dead=None; src=[]; un=dict(d.execute('select id,name from unit')); 
        for g in M:
            H[g]+=[(t,100*x/m) for t,x,m in d.execute('select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ?',(run,g,a,b)) if m]
            for t,x,m,k,s in d.execute('select t,hp,max_hp,killed,source from damage_taken where run_id=? and guid=? and t between ? and ?',(run,g,a,b)):
                if m: H[g].append((t,100*x/m))
                src.append((t,s))
                if k and g==tk and not dead: dead=t
            for t,ta,x,m in d.execute('select t,target,target_hp,target_max_hp from heal_done where run_id=? and guid=? and t between ? and ?',(run,g,a,b)):
                if un.get(ta) in byname and m and x is not None: H[byname[un[ta]]].append((t,100*x/m))
        for g in H: H[g].sort()
        src.sort(key=lambda x:x[0]); ST=[s[0] for s in src]
        A=C.defaultdict(list)
        for t,g,sp,w,k in d.execute('select t,guid,spell,what,stacks from member_aura where run_id=? and instance_id=? and t<? and spell in(54149,223819,31884,414273,53563,156910,1244893,1245369,1241410) order by t,id',(run,inst,b)): A[g,sp].append((t,w,k))
        def has(g,s,t):
            v=False
            for x,w,k in A.get((g,s),()):
                if x>t-20: break
                v=w!=2
            return v
        def at(g,t):
            L=H[g]; k=bisect.bisect_right(L,(t-1,999))-1
            return L[k][1] if k>=0 else 100.
        ev=[]
        for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('blow_heal','cast_verified','cast_unverified','cast_refused') order by t",(run,h,a,b+3000)):
            j=json.loads(p); s=SP.get(j.get('spell'))
            if not s or ty=='cast_refused': continue
            if ty=='blow_heal':
                if j.get('what') not in('cast','tank_first'): continue
                ev.append((t,t+j.get('cast_ms',0),s,j['target'],j['what'],j))
            else: ev.append((t-j.get('read_ms',0),t-300,s,j.get('target'),'row',j))
        ev.sort(key=lambda x:x[0]); rows=[]; power=0
        for t0,te,s,tn,how,j in ev:
            if t0>=b: break
            if how=='row' and rows and rows[-1]['s']==s and rows[-1]['how']!='row' and abs(rows[-1]['ms']-t0)<200: continue
            iol,dp=has(h,54149,t0),has(h,223819,te)
            before=power
            if s in('WoG','SotR','LoD','EF'): power=max(0,power-(0 if dp else 3)); 
            else: power=min(5,power+{'FoL':1,'HL':1,'HS':1,'J':2 if iol else 1,'HoW':2 if iol else 1,'Arm':3}.get(s,0))
            hn={g:at(g,t0) for g in M if at(g,t0)>0}; 
            if not hn: continue
            low=min(hn,key=hn.get); tg=byname.get(tn)
            n=len({x[1] for x in src[bisect.bisect_left(ST,t0-4000):bisect.bisect_right(ST,t0+1000)]})
            rows.append(dict(ms=t0,t=(t0-st)/1000,te=(te-st)/1000,s=s,how=how,tg='tank' if tg==tk else 'self' if tg==h else 'other' if tg else 'enemy',thp=j.get('hp_pct',hn.get(tg)),tank=at(tk,t0),self=at(h,t0),low=hn[low],loww='tank' if low==tk else 'self' if low==h else 'other',p=before,iol=iol,dp=dp,aw=has(h,31884,t0),hod=has(h,414273,t0),n=n,bol=bool(tg and has(tg,53563,t0)),bof=bool(tg and has(tg,156910,t0)),bos=bool(tg and has(tg,1244893,t0)),mana=(j.get('power_before') or 0)/250000,dead=bool(dead and t0>=dead),j=j))
        out.append(dict(inst=inst,route=ro,rows=rows,dead=(dead-st)/1000 if dead else None,H=H,M=M,h=h,tk=tk,st=st))
    return out
if __name__=='__main__':
    for n in('or',): pickle.dump(load(f'{n}.sqlite'),open(f'{n}.pkl','wb'))
