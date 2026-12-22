"""avatar.py: +24 parties at the first gather of route pull 20 (chain 72): what it was chosen with, the healer's mana at the last heal gate, Bloodlust and group cooldowns ready, and whether a wipe follows within 220 s"""
import sqlite3,json,os
W=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
for db,r in (('run7',5),('run8',6),('ixa',4),('ixb',5)):
    c=sqlite3.connect(f'file:{W}/{db}.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot')); T={}
    for t,p in c.execute("select t,payload from event where run_id=? and type='keystone'",(r,)):
        d=json.loads(p)
        if d['result']=='running' and d['level']==24: T[d['holder'][-2:]]=t
    for s,t0 in sorted(T.items()):
        q=','.join(str(g) for g,n in N.items() if n[-2:]==s); a=None; m=None; w=None
        for t,ty,p in c.execute(f"select t,feature||'.'||type,payload from event where run_id=? and guid in ({q}) and t>=? and feature in('pull','wipe') and type in('capacity','pull','wipe') order by t",(r,t0)):
            d=json.loads(p)
            if ty=='pull.pull' and d.get('healer_mana_min') is not None: m=round(d['healer_mana_min'])
            if ty=='pull.capacity' and d.get('result')=='decide' and d['chain']==72 and not a: a=(t,m,d)
            if ty=='wipe.wipe' and a and not w: w=(t-a[0])/1000
        if a: d=a[2]; print(db,s,round((a[0]-t0)/1000),'chosen',d['chosen'],'beside',d['beside'],'mana',a[1],'lust',d['lust'],'group',round(d.get('group_ready') or 0,2),'burst',round(d.get('burst_ready') or 0,2),'wipe after',w and round(w))
