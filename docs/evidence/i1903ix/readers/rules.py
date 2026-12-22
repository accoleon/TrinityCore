"""rules.py DB RUN: every firing of the rules by party: a gather that goes on, a way pull with what its search tried, the packs that leave a way pull"""
import sqlite3,json,re,sys,os
W=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); c=sqlite3.connect(f'file:{W}/{sys.argv[1]}.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); T={}
for t,p in c.execute("select t,payload from event where run_id=? and type='keystone'",(sys.argv[2],)):
    d=json.loads(p)
    if d['result']=='running': T[d['holder'][-2:]]=t
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and (type='approach' and payload like '%way_pull%' or type='plan' and payload like '%way_rest%' or type='chain' and payload like '%goes_on%') order by guid,t",(sys.argv[2],)):
    d=json.loads(p); s=N[g][-2:]; x=d.get('tried',''); m=re.search(r'(through .*|, none without.*|, opens without.*)',x)
    print(s,round((t-T[s])/1000),d['result'],'to',d.get('head_spawn') or d.get('next_pull') or '',d.get('chosen',''),x[x.rfind('round 1 yd to'):][:230])
