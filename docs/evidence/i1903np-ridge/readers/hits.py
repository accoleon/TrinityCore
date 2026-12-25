# hits on members other than the tank after the first boss, a key: ours beside every logged run. usage: hits.py SPELL ...
import sys,sqlite3,pickle,statistics as S,collections as C
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))
d=sqlite3.connect("file:nm.sqlite?mode=ro",uri=True)
print('sample',next(h for u in R[0]['U'].values() for h in u['hit']))
for sp in map(int,sys.argv[1:]):
    a=[]; amt=[]
    for r in R:
        o=[h for u in r['U'].values() for h in u['hit'] if h[4]==sp and not h[1]]; t=[h for u in r['U'].values() for h in u['hit'] if h[4]==sp and h[1]]
        a.append((len(o),len(t))); amt+= [h[2] for h in o]
    b=[]; k=[]
    for inst,st in d.execute("select instance_id,started_ms from keystone_run where run_id=5"):
        tk=d.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=5 and k.instance_id=? and role='tank'",(inst,)).fetchone()[0]
        q=d.execute("select guid,damage+coalesce(absorbed,0),killed from damage_taken where run_id=5 and instance_id=? and spell=?",(inst,sp)).fetchall()
        b.append((sum(x[0]!=tk for x in q),sum(x[0]==tk for x in q))); k+=[x[1] for x in q if x[0]!=tk]
    print(sp,'logs (others,tank) mean',S.mean(x[0] for x in a),S.mean(x[1] for x in a),'median amount',S.median(amt) if amt else None,'| ours',S.mean(x[0] for x in b),S.mean(x[1] for x in b),'amount',S.median(k) if k else None)
