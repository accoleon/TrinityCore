import sqlite3,collections as C
# seconds in which 4+ swings came and half or more from behind; landed share front/behind; nearest preceding cause
T=C.Counter()
for db in('pj',):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440' order by 2").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        S=C.defaultdict(list)
        for t,o,f in d.execute("select t,original,front from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?",(ru,g,st+36000,st+130000)): S[(t-st)//1000].append((f,(o or 0)>0)); T[('front' if f else 'behind'),(o or 0)>0]+=1
        bad=[s for s in sorted(S) if sum(1 for x in S[s] if not x[0])>=max(2,len(S[s])/2)]
        rel=[round((t-st)/1e3) for t, in d.execute("select t from event_row where instance_id=? and type='stand' and payload like '%relief_run%'",(inst,))]
        # runs of bad seconds
        R=[]
        for s in bad:
            if R and s-R[-1][1]<=2: R[-1][1]=s
            else: R.append([s,s])
        print(db,inst,'relief',rel,'behind',[tuple(x) for x in R])
print(T)
