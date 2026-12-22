"""press.py: every press of a party's group cooldowns in the first 900 s, with health lost in 5 s, lowest member, members <=40, incoming projection; plus deaths and which cooldowns were ready at each"""
import sys,bisect
from lib import *
CD={108280:('HT',120),98008:('SL',174),97462:('RC',180)}
runs=[('r4',3),('r5',2)]
lim=float(sys.argv[1]) if len(sys.argv)>1 else 900
import pickle
store={}
for r,R in runs:
    c=connect('../%s.sqlite'%r);n,K=keys(c,R)
    for s in sorted(K):
        t0,lv,inst=K[s];M={g:SP[x[:4]] for g,x in n.items() if x[-2:]==s and x[:4] in SP};q=','.join(map(str,M))
        loss=[];hp=[];press=[];inc=[];dead=[]
        for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and guid in ({q}) and ((feature='damage' and type='taken') or (feature='death' and type in('died','revived')) or (feature='heal' and type in('projection')) or (feature='timeline' and type='group_cooldown')) order by t,id",(R,t0,t0+lim*1000)):
            d=J(p);u=(t-t0)/1000
            if ty=='taken' and d.get('max_hp'):
                loss.append((u,100*d.get('health_removed',0)/d['max_hp']));hp.append((u,g,100*max(0,d['hp']-d.get('health_removed',0))/d['max_hp']))
            elif ty=='projection':
                inc.append((u,d['party_incoming_6s_pct']));
                if d.get('member_guid') in M:hp.append((u,d['member_guid'],d['now_pct']))
            elif ty=='group_cooldown':press.append((u,g,d['spell'],d['party_incoming_6s_pct'],d.get('order_id')))
            elif ty=='died':dead.append((u,g))
        # reason of orders
        reas={}
        for t,p in c.execute(f"select t,payload from event where run_id=? and t between ? and ? and guid in ({q}) and feature='controller' and type='order' and payload like '%\"kind\":\"group_cooldown\"%' and payload like '%\"state\":\"fired\"%'",(R,t0,t0+lim*1000)):
            d=J(p);reas[d['order_id']]=d['reason'] or d['driver']
        store[r,s]=(M,loss,hp,press,inc,dead,lv,reas)
pickle.dump(store,open('press.pkl','wb'))
def at(store,k,u):
    M,loss,hp,press,inc,dead,lv,reas=store[k]
    l=sum(v for t,v in loss if u-5<=t<=u);cur={}
    for t,g,h in hp:
        if t>u:break
        cur[g]=h
    dd={g for t,g in dead if t<u and u-t<60 and not any(t<t2<=u and g2==g and h>0 for t2,g2,h in hp)}
    v=[h for g,h in cur.items() if g not in dd]
    i=[v2 for t,v2 in inc if u-1.5<=t<=u]
    return l,min(v or [100]),sum(h<=40 for h in v),(i[-1] if i else 0)
if __name__=='__main__':
    for k in store:
        M,loss,hp,press,inc,dead,lv,reas=store[k]
        print(k,'+%d'%lv,' '.join('%.0f:%s%s[l%.0f low%.0f i%.0f]'%(u,CD.get(sp,(str(sp),))[0],{'own':'','group_deadly':'*'}.get(reas.get(o),'+'+str(reas.get(o))),*[at(store,k,u)[x] for x in(0,1)],i) for u,g,sp,i,o in press),'DEAD',' '.join('%.0f%s'%(u,M[g][:2]) for u,g in dead))
