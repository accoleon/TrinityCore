from lib import *
for p,lab in ((J+'rh.sqlite','rh'),('/tmp/rv/rv.sqlite','rv')):
    for i,P in enumerate(ours(p,'blood')):
        r=P.d.execute("select (d.t-?)/1000,sum(health_removed),count(distinct guid) from damage_taken d where run_id=? and instance_id=? and spell=1238725 and t between ? and ? group by 1 order by 1",(P.st,P.run,P.inst,P.st+90000,P.st+190000)).fetchall()
        print(lab,i,'Feast of Misery seconds',len(r),'damage %.1f M'%(sum(x[1] or 0 for x in r)/1e6),'from',r[0][0] if r else None,'to',r[-1][0] if r else None)
