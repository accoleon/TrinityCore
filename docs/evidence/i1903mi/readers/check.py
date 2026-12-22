"""check.py DB START END: per staged Guardian, casts a minute, the sequence, Moonfire's tick against its hit, both hits of a Galactic Guardian Moonfire."""
import sqlite3,json,sys,statistics as st,collections as C
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True);a,b=int(sys.argv[2]),int(sys.argv[3])
N={192081:'Ironfur',77758:'Thrash',8921:'Moonfire',33917:'Mangle',22842:'FrenzReg',6807:'Maul',204066:'Beam',102558:'Inc',22812:'Barkskin',768:'CatForm',5487:'BearForm',1261867:'HeartWild',1261868:'HeartWild',1269658:'WildG',61336:'SurvInst'}
for q,n in c.execute("select guid,name from bot where name like 'Brelgeif%'").fetchall():
    E=[(t,ty,json.loads(p)) for t,ty,p in c.execute("select t,feature||'.'||type,payload from event where guid=? and t between ? and ? and subsystem='Combat' order by t,id",(q,a,b))]
    ca=[(t,j) for t,k,j in E if k in('rotation.cast_verified','rotation.cast_unverified')]
    if not ca: continue
    m=(ca[-1][0]-ca[0][0])/60000; t0=ca[0][0]; inc=[(t,t+33000) for t,j in ca if j['spell']==102558]; I=lambda t:any(x<=t<=y for x,y in inc)
    im=sum(min(y,ca[-1][0])-x for x,y in inc)/60000
    for w,mm in((True,im),(False,m-im)):
        r=C.Counter(N.get(j['spell'],j['spell']) for t,j in ca if I(t)==w); print(n,'Incarnation' if w else 'outside','%.1f min'%mm,{k:round(v/mm,1) for k,v in r.most_common()} if mm>.1 else '')
    print('  ',' '.join('%.1f:%s@%s'%((t-t0)/1000,N.get(j['spell'],j['spell']),(j.get('power_before')or 0)//10) for t,j in ca))
    D=[(t,j) for t,k,j in E if k=='damage.done']
    mf=[(t,j['target_guid'],j['amount']/(2 if j['crit'] else 1),j['kind']) for t,j in D if j['spell']==164812]
    r=[]
    for t,g,x,k in mf:
        if k!='periodic':
            nx=[y for u,h,y,kk in mf if h==g and kk=='periodic' and t<u<t+2300]
            if nx: r.append(nx[0]/x)
    pl=[x for x in r if x>.5]; gg=[x for x in r if x<=.5]
    print('   tick/hit plain %.3f (%d)'%(st.median(pl),len(pl)) if pl else '','Galactic Guardian %.3f (%d)'%(st.median(gg),len(gg)) if gg else '')
    H=[(t,g[-4:],round(x)) for t,g,x,k in mf if k!='periodic']; o=[]
    for h in H:
        if o and h[0]-o[-1][0][0]<=60: o[-1].append(h)
        else: o.append([h])
    print('   direct hits together:',[[ (y[1],y[2]) for y in x] for x in o][:26])
    ff=C.defaultdict(list)
    for t,j in D:
        if j['spell']==274838: ff[j['kind']].append((round((t-t0)/1000,1),round(j['amount']/(2 if j['crit'] else 1))))
    print('   Feral Frenzy',dict(ff)); tot=C.Counter()
    for t,j in D: tot[j['spell']]+=j['amount']
    s=sum(tot.values()); print('   damage a second %.0fk'%(s/m/60000),{k:'%.1f%%'%(100*v/s) for k,v in tot.most_common(9)})
