"""cmp.py T0_MS T1_MS NAME_PREFIX WHO : per spell of our bots in the window: events, mean non-crit hit, casts/min, beside the logged player's."""
import sqlite3,json,sys,collections as C,statistics as st
W='/home/accoleon/wowmidnight-runtime/tmp-kt/'; t0,t1,pre,who=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],int(sys.argv[4])
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903kt/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
g=dict(c.execute("select guid,name from bot where name like ?",(pre+'%',)))
D=C.defaultdict(list);P=C.defaultdict(list);H=C.defaultdict(list);K=C.Counter()
for gid,k,p in c.execute("select guid,subsystem||'.'||feature||'.'||type,payload from event where t between ? and ?",(t0,t1)):
    if gid not in g: continue
    d=json.loads(p)
    if k=='Combat.damage.done' and not d.get('crit'): (P if d.get('source_entry') else D)[d['spell']].append(d['amount'])
    elif k=='Combat.heal.done' and not d.get('crit'): H[d['spell']].append(d.get('amount',0))
    elif k=='Combat.rotation.cast_verified': K[d['spell']]+=1
r=sqlite3.connect(f'file:{W}ref.sqlite?mode=ro',uri=True); M=(t1-t0)/60000*len(g)
def ref(ty,ab):
    L=[]
    for a,js in r.execute("select amount,js from ev where who=? and side='source' and (src=? or ?=8) and type=? and ab=?",(who,who,who,ty,ab)):
        e=json.loads(js)
        if e.get('hitType')==1: L.append(a+(e.get('absorbed') or 0)+(e.get('overheal') or 0))
    return L
m=lambda L:round(st.median(L)) if L else 0
for nm,X,ty in(('DAMAGE',D,'damage'),('PET',P,'damage'),('HEAL',H,'heal')):
    print(nm,'spell n median | log n median ratio')
    for ab,L in sorted(X.items(),key=lambda x:-sum(x[1]))[:26]:
        R=ref(ty,ab); print(' ',ab,len(L),m(L),'|',len(R),m(R),round(m(L)/m(R),2) if m(R) else '-')
print('CASTS/min ours, log'); T=30.4
for ab,n in K.most_common(30): print(' ',ab,round(n/M,2),round(r.execute("select count(*) from ev where who=? and side='source' and type='cast' and ab=?",(who,ab)).fetchone()[0]/T,2))
