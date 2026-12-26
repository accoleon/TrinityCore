"""notice.py ARCHIVE...: creature_woken rows whose enemy is a member with an open gate errand: how the fight began, yards to the enemy, whether the party fought within 30 yd of the tank's pack"""
import sqlite3,sys,json
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); err={}
    for t,g,p in c.execute("select t,guid,payload from event_row where feature='controller' and type='order' and payload like '%\"kind\":\"gate\"%' order by t"):
        p=json.loads(p)
        if p.get('step')!='use': continue
        o=err.setdefault((g,p['order_id']),[t,None])
        if p['state'] in('cancelled','expired','landed','failed','missed') and not o[1]: o[1]=t
    sp=dict((g,(s,n)) for g,s,n in c.execute("select guid,spec,name from keystone_member")); keys=dict(c.execute("select instance_id,started_ms from keystone_run"))
    low={i:(l,n) for i,l,n in c.execute("select id,low,name from unit")}; n=tot=0
    for t,i,how,en,yd,cn in c.execute("select cc.begin_ms,w.instance_id,w.how,w.enemy,w.enemy_yd,u.name from creature_woken w join creature_combat cc on cc.id=w.combat left join unit u on u.id=cc.unit"):
        g=low.get(en,(0,''))[0]; tot+=1
        if g not in sp or low[en][1]!=sp[g][1] or sp[g][0]==250: continue
        if any(a<=t<=(b or a+60000) for (h,_),(a,b) in err.items() if h==g): n+=1; print(f[:2],sp[g][1][-2:],round((t-keys[i])/1000),sp[g][0],cn,how,round(yd or -1))
    print(f,'rows',tot,'on an errand',n)
