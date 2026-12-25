import pickle,sqlite3,collections as C,statistics as S,math
A='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/'
L=pickle.load(open(A+'tombdmg.pkl','rb')); D=pickle.load(open(A+'tombcasts.pkl','rb'))
for r,k in L.items():
    if k['level']<18: continue
    for g,sp in k['pl'].items():
        if sp!='Shaman-Elemental': continue
        ev=[e for e in k['ev'] if e[1]==g and e[2]=='Earthquake']
        by=C.defaultdict(list)
        for e in ev: by[round(e[0],1)].append(e[4])
        lvl=C.defaultdict(list)
        for t,v in by.items(): lvl[len(v)]+=v
        ct=sorted(c[0] for c in D.get(r,{'casts':[]})['casts'] if c[1]==g and c[2]=='Earthquake')
        print('LOG',r,k['level'],'hits',len(ev),'ticks',len(by),'per hit median',[S.median(x[4] for x in ev)] if ev else 0,'by tombs in the tick',{n:(len(v),round(S.median(v)/1000,1)) for n,v in sorted(lvl.items())})
        print('   amounts k',sorted(round(e[4]/1000) for e in ev)[:60]); print('   casts',[round(x) for x in ct][:14],'names',C.Counter(e[2] for e in k['ev'] if e[1]==g).most_common(14))
d=sqlite3.connect('file:oa.sqlite?mode=ro',uri=True)
el=[g for g, in d.execute('select distinct guid from keystone_member where spec=262')]
for s in (77478,298765):
    q=d.execute(f"select d.t,d.guid,d.amount+coalesce(d.absorbed,0),d.flags,u.entry from damage_done d join unit u on u.id=d.target where d.run_id=5 and d.spell=? and d.guid in ({','.join(map(str,el))})",(s,)).fetchall()
    n=C.Counter((x[0],x[1]) for x in q); 
    for tomb in (1,0):
        z=[x for x in q if (x[4]==246591)==bool(tomb)]
        if not z: continue
        print('OURS',s,'tomb' if tomb else 'others','hits',len(z),'non-crit median',S.median([x[2] for x in z if not x[3]&2] or [0]),'crit median',S.median([x[2] for x in z if x[3]&2] or [0]),'crit %.0f%%'%(100*sum(bool(x[3]&2) for x in z)/len(z)),'by targets',{m:round(S.median([x[2] for x in z if n[x[0],x[1]]==m and not x[3]&2] or [0])/1000,1) for m in range(1,9)})
