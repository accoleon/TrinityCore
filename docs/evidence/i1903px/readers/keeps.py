"""keeps.py SET: each press of Alter Time without a second press: the Mage's health at the press, 1.5 s after it and as the aura ends (10 s)"""
import sqlite3,sys,json
c=sqlite3.connect(f'/tmp/px/{sys.argv[1]}/ev.sqlite')
R=c.execute("select t,guid,run_id,instance_id,json_extract(payload,'$.what'),json_extract(payload,'$.hp_pct') from event_row where type='health_return' order by t").fetchall(); n=0
hp=lambda g,r,t:(c.execute('select round(hp*100.0/max_hp) from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1',(g,r,t)).fetchone() or [None])[0]
for t,g,r,i,w,h in R:
    if w!='kept': continue
    if any(x[1]==g and x[2]==r and x[4]=='taken_back' and 0<x[0]-t<10500 for x in R): continue
    t0=c.execute('select started_ms from keystone_run where run_id=? and instance_id=?',(r,i)).fetchone()[0]; n+=1
    low=c.execute('select min(hp*100/max_hp) from member_sample where guid=? and run_id=? and t between ? and ?',(g,r,t,t+9500)).fetchone()[0]
    print(i,round((t-t0)/1e3),'press',round(h),'after 1.5 s',hp(g,r,t+1500),'lowest',low,'before the end',hp(g,r,t+9500),'after it',hp(g,r,t+10600))
print('presses without a second',n)
