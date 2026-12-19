import sqlite3,sys,json,statistics
db,run,grp=sys.argv[1],int(sys.argv[2]),sys.argv[3]
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
rows=c.execute("select t,type,payload from event where run_id=? and feature='pull' and payload like ?",(run,f'%{grp}%')).fetchall()
pulls=[t for t,ty,p in rows if ty=='pull' and json.loads(p).get('result')=='pulling']
kills=sum(1 for t,ty,p in rows if ty=='kill')
ps=[t for t,ty,p in rows if ty=='prepull' and json.loads(p).get('result')=='started']
deaths=[json.loads(p).get('deaths') for t,ty,p in rows if ty=='pull' and json.loads(p).get('result')=='cleared']
end=ps[0] if ps else pulls[-1]
gaps=[(b-a)/1000 for a,b in zip(pulls,pulls[1:]) if b<=end]
n=len([p for p in pulls if p<=end])
dur=(end-pulls[0])/60000
print(grp,"pulls_to_boss",n,"dur_min %.1f"%dur,"pulls/min %.2f"%(n/dur),"gap_median %.1f"%statistics.median(gaps),"gap_min %.1f"%min(gaps),"kills",kills,"sum_deaths",sum(d or 0 for d in deaths))
