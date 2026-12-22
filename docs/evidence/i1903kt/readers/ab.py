"""ab.py T0 [SECONDS] : the tanks of parties a-c in one window: damage, healing, damage taken, casts a minute, Vampiric Blood seconds."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903kt/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
t0=int(sys.argv[1]); s=int(sys.argv[2]) if len(sys.argv)>2 else 90
for pre in ('Kedrelsor',) if len(sys.argv)<4 else (sys.argv[3],):
    tot=C.Counter();K=C.Counter()
    ids={g:n for g,n in c.execute("select guid,name from bot where name like ?",(pre+'%',)) if n[-1] in 'abc'}
    for g,k,p in c.execute("select guid,feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat'",(t0+5000,t0+5000+s*1000)):
        if g not in ids: continue
        d=json.loads(p); n=ids[g][-1]
        if k in('damage.done','damage.white','damage.pet_white'): tot[(n,'done')]+=d.get('amount',0) if k=='damage.done' else 0
        elif k=='heal.done': tot[(n,'heal')]+=d.get('effective',d.get('amount',0))
        elif k=='damage.taken': tot[(n,'taken')]+=d.get('damage',0)
        elif k=='rotation.cast_verified': K[d['spell']]+=1
    for n in 'abc': print(pre+n,{x:round(tot[(n,x)]/s) for x in('done','heal','taken')})
    print('mean dps',round(sum(tot[(n,'done')] for n in 'abc')/3/s),'casts/min',{a:round(v/3/s*60,1) for a,v in K.most_common(14)})
