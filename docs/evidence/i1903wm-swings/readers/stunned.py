"""stunned.py ARCHIVE: Pulverize hits on the tank and the swings that land on it in the 4 s of its stun, beside its avoidance otherwise; what followed; when the healer's externals went out."""
from common import *
for k,(l,run,inst,s,e) in KEYS.items():
    g=guids(k,250)[0]
    for t,h,m in c.execute("select t,health_removed+absorbed,max_hp from damage_taken where guid=? and run_id=? and spell=1240280 and kind='spell' and t between ? and ? order by t",(g,run,s,e)).fetchall():
        R=c.execute("select outcome,health_removed+absorbed from damage_taken where guid=? and run_id=? and kind='melee' and t between ? and ?",(g,run,t+50,t+4000)).fetchall()
        lo=c.execute("select min(hp*1.0/max_hp) from member_sample where guid=? and t between ? and ?",(g,t,t+5000)).fetchone()[0]
        print(l,f"{sec(k,t):.1f} strike {h/m:.2f}; swings in the stun {len(R)} avoided {sum(o in('parry','dodge') for o,_ in R)} missed {sum(o=='miss' for o,_ in R)} share {sum(x or 0 for _,x in R)/m:.2f}; lowest health in 5 s {lo:.2f}; died within 6 s {[round((d-t)/1000,1) for d,q,_ in rows(k,'death','died',t,t+6000) if q==g]}")
