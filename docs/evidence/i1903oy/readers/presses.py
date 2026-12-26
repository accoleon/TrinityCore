import sqlite3,json,collections as C,pickle,bisect,statistics as S
ids=pickle.load(open('cdids.pkl','rb'))
T={104:'Guardian',250:'Blood',268:'Brewmaster'}
WANT={'Barkskin','Survival Instincts','Vampiric Blood','Icebound Fortitude','Anti-Magic Shell','Lichborne','Dancing Rune Weapon','Fortifying Brew','Celestial Infusion'}
for db,run in(('on',4),('ov',2),('oy',2)):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True)
    K={k:(i,r,s) for k,i,r,s in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=?',(run,))}
    print('=====',db)
    A=C.defaultdict(lambda:[0,[],[],C.Counter()])
    for k,(i,r,st) in K.items():
        for g,sp in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)):
            if sp not in T: continue
            H=d.execute('select t,health_removed+coalesce(absorbed,0),100.0*hp/max_hp,max_hp from damage_taken where run_id=? and guid=? and t>? and max_hp>0 order by t',(run,g,st)).fetchall(); ht=[h[0] for h in H]
            ev=[(t,ty,f,json.loads(p)) for t,ty,f,p in d.execute("select t,type,feature,payload from event_row where run_id=? and guid=? and t>? and (type in('cast_verified','defensive_worth') or type='defensive' or (type='order' and payload like '%\"defensive\"%')) order by t",(run,g,st))]
            orders=[(t,j.get('spell'),j.get('reason'),j.get('state'),j.get('driver_spell') or j.get('driver')) for t,ty,f,j in ev if ty=='order']; worth=[(t,j['spell']) for t,ty,f,j in ev if ty=='defensive_worth']; last={}
            for t,ty,f,j in ev:
                if ty not in('cast_verified','defensive'): continue
                n=ids.get(j.get('spell'))
                if n not in WANT or t-last.get(n,-9e9)<3000: continue
                last[n]=t
                src='worth rule' if any(0<=t-a<4000 and ids.get(s)==n for a,s in worth) else 'hit order' if any(-500<=t-a<4000 and ids.get(s)==n and st_ in('issued','accepted','fired') and why!='own' for a,s,why,st_,_ in orders) else 'row or guard plan'
                j0=bisect.bisect_left(ht,t); hp=H[j0-1][2] if j0 and t-ht[j0-1]<4000 else None
                loss=sum(100*h[1]/h[3] for h in H[j0:bisect.bisect_left(ht,t+8000)])
                a=A[T[sp],src]; a[0]+=1; a[2].append(loss); a[3][n]+=1
                if hp is not None: a[1].append(hp)
    for k,a in sorted(A.items()): print(k,'n',a[0],'health',a[1] and round(S.median(a[1])),'damage in 8 s after, % of health',round(S.median(a[2])),dict(a[3].most_common(5)))
