from split import *
import sqlite3
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r; R=refside("24460440"); N=R['names']; m=next(g for g,s in R['members'].items() if s=="Monk-Brewmaster"); a=stack0(R['hits'])
E=[e for e in r.events("DamageTaken","Friendlies",a,a+70) if e.get('targetID')==m and e['type']=='damage']
def show(lab,X,H,hp):
    # X: t, name, raw(after armour, before stagger), taken (health+absorb), staggered, absorbed
    T=defaultdict(lambda:[0,0,0,0,0])
    for t,n,un,am,ab in X: q=T[n]; q[0]+=1;q[1]+=un;q[2]+=am;q[3]+=ab
    print(lab,'per s, thousands: health lost %.0f absorbed %.0f unmitigated %.0f hits %d'%(sum(x[3] for x in X)/6e4,sum(x[4] for x in X)/6e4,sum(x[2] for x in X)/6e4,len(X)),'| heals got',{k:round(v/6e4) for k,v in H.most_common(9)},'sum',round(sum(H.values())/6e4))
    print('    ',{n:(q[0],round(q[1]/6e4),round(q[2]/6e4),round(q[3]/6e4)) for n,q in sorted(T.items(),key=lambda x:-x[1][2])[:8]},'(hits, unmitigated, lost, absorbed)')
X=[(r.fs(e['timestamp']),nm(e['abilityGameID'],N),e.get('unmitigatedAmount',0),e.get('amount',0),e.get('absorbed',0)) for e in E if r.fs(e['timestamp'])<a+60]
H=Counter()
for e in r.events("Healing","Friendlies",a,a+60):
    if e.get('targetID')==m and e['type']=='heal': H[nm(e['abilityGameID'],N)]+=e.get('amount',0)
show('log',X,H,0)
hp=[(e.get('hitPoints'),e.get('maxHitPoints')) for e in E if e.get('maxHitPoints')]
print('  log max hp',hp[:1],'attackpower/armor sample',{k:E[0].get(k) for k in E[0]})
for b in ("/tmp/nn/w/nfw","/tmp/ng/nk","/tmp/nn/w/nn"):
    O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite'); hc=[x[1] for x in db.execute("pragma table_info(heal_done)")]
    if b.endswith('nfw'): print('heal_done',hc)
    for o in O:
        if "Monk-Brewmaster" not in o['members'].values(): continue
        m=next(g for g,s in o['members'].items() if s=="Monk-Brewmaster"); a=stack0(o['hits']); lo,hi=o['start']+a*1000,o['start']+(a+60)*1000
        D=db.execute("select t,spell,original,health_removed,absorbed,staggered,max_hp,armor,kind,outcome from damage_taken where guid=? and t between ? and ?",(m,lo,hi)).fetchall()
        X=[(t,nm(s or 0),og or 0,h or 0,(ab or 0)) for t,s,og,h,ab,*_ in D]
        H=Counter()
        try:
            for s,am in db.execute("select spell,sum(effective) from heal_done where target_guid=? and t between ? and ? group by 1",(m,lo,hi)): H[nm(s)]+=am
        except Exception as e: H['?']=0; print(e)
        show(b[-3:]+' '+o['label'],X,H,0); print('     maxhp',D[0][6],'armor',D[0][7],'staggered/s',round(sum(d[5] or 0 for d in D)/6e4),'outcomes',dict(Counter(d[9] for d in D if (d[1] or 0)<=1)))
