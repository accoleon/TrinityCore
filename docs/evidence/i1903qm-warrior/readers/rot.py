from lib import *
# rotation-pressed charges at a creature that walks to the tank, 8+ yd from the tank: per wave, and what the member lost in the 5 s after
import sys
def run(p,path=None):
    n=c=lost=dead=0
    for d,rn,i,st,en,m in keys(p,path=path):
        w=next(g for g,s,_,_ in m if s==71); tk=next(g for g,_,r,_ in m if r=='tank')
        if i>8: continue
        for t, in d.execute("select t from event_row where run_id=? and guid=? and type='cast' and json_extract(payload,'$.spell')=100 and t between ? and ?",(rn,w,st,en)).fetchall():
            n+=1
            a=d.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(rn,w,t+600,t+1300)).fetchone()
            b=d.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(rn,tk,t-250,t+600)).fetchone()
            if not a or not b: continue
            y=math.dist(a,b)
            l=d.execute('select coalesce(sum(health_removed)*100.0/max(max_hp),0),coalesce(max(killed),0) from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?',(rn,w,t,t+5000)).fetchone()
            if y>8: c+=1; lost+=l[0]>20; dead+=l[1]>0
    print(p,'rotation charges',n,'landing over 8 yd from the tank',c,'then over 20 % by swings',lost,'died',dead)
for p in OURS: run(p)
run('qm','qm.sqlite')
