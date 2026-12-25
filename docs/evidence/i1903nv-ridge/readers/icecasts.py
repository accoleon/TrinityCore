# our mages under Ice Cold 414658: own spells' damage events and share of uses with any, Pulverize hits taken in it. usage: icecasts.py DB RUN
import sys,sqlite3,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); n=[]; c=[]; hits=0
for t,g in d.execute("select t,guid from member_aura where run_id=? and spell=414658 and what=0",(run,)).fetchall():
    n.append(d.execute("select count(distinct t/300) from damage_done where run_id=? and guid=? and spell>0 and t between ? and ?",(run,g,t+1500,t+5800)).fetchone()[0])
    c.append(d.execute("select count(*) from event_row where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,g,t+300,t+5800)).fetchone()[0])
    hits+=d.execute("select count(*) from damage_taken where run_id=? and guid=? and spell=1240280 and t between ? and ?",(run,g,t,t+6000)).fetchone()[0]
print('uses',len(n),'| verified casts in it: median',S.median(c),'uses with none',sum(x==0 for x in c),'| damage moments median',S.median(n),'| Pulverize hits in it',hits)
