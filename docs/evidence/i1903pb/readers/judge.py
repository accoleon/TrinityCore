"""The run's checks: judge.py DB:RUN...
1 healer inside the cloud (Harsh Winter ticks of the healer beside the others' mean); 2 Cryo Surge ticks on the bearer and on others; steps out of a sheltering bearer's circle;
3 root orders with an immunity and the Sentinel's empty circles; 4 volley hits and jumps out of a strike; 5 a member's death with Cryo Surge on it and what the dispellers did in the 8 s before."""
import json,sqlite3,sys
from collections import Counter,defaultdict as D
for a in sys.argv[1:]:
    p,run=a.rsplit(':',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); run=int(run); tot=Counter(); print('==',a)
    for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
        q=lambda sql,*x:c.execute(sql,(run,i,*x)).fetchall()
        hw=D(int); [hw.__setitem__(g,n) for g,n in q('select guid,count(*) from damage_taken where run_id=? and instance_id=? and spell=1309964 group by 1')]
        h=[g for g in M if M[g][2]=='healer'][0]; oth=[hw[g] for g in M if g!=h]
        B=D(dict); app={}
        for t,ty,pl in q("select t,type,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type in ('applied','ended') order by id"):
            d=json.loads(pl)
            if d.get('aura')!=1239860: continue
            if ty=='applied': app[d['app']]=[t,None,d['target_guid']]
            elif d['app'] in app: app[d['app']][1]=t
        own=nb=0
        for t,g in q('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1239871'):
            if any(x[2]==g and x[0]-300<=t<=(x[1] or x[0]+10000)+300 for x in app.values()): own+=1
            else: nb+=1
        ev=Counter()
        for t,g,ty,pl in q("select t,guid,type,payload from event_row where run_id=? and instance_id=? and (payload like '%\"aura_spell_id\":1239860%' or payload like '%strike_jump%' or type='root_order' or (type='order' and payload like '%\"need\":\"reach\"%' and payload like '%issued%'))"):
            d=json.loads(pl)
            if ty=='root_order': ev['root '+str(d.get('name'))]+= d.get('name') in('Divine Shield','Ice Block','Cloak of Shadows')
            elif d.get('what')=='strike_jump': ev['strike_jump']+=1; print('   jump',round((t-s)/1000,1),M[g][1],{x:d[x] for x in('run_yd','drop_yd','lands_in_ms','spell_id')})
            elif ty=='order': ev['reach order '+M[g][2]]+=1
            else: ev['circle '+str(d.get('what'))]+=1
        vol=q('select count(*) from damage_taken where run_id=? and instance_id=? and spell=1247030')[0][0]
        print(rt,'i%d'%i,'harsh healer',hw[h],'others',sum(oth)/4,'cryo own',own,'neighbour',nb,'volley hits',vol,{x:n for x,n in ev.items() if n})
        tot['hh_'+rt[:5]]+=hw[h]; tot['ho_'+rt[:5]]+=sum(oth)/4; tot['own_'+rt[:5]]+=own; tot['nb_'+rt[:5]]+=nb
        for t,g in q('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 order by t'):
            x=[y for y in app.values() if y[2]==g and y[0]<=t<=(y[1] or t)+400]
            top=q('select spell,sum(health_removed) from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ? group by 1 order by 2 desc limit 4',g,t-6000,t)
            pos=c.execute('select x/100,y/100 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone()
            print('   DEATH %.1f'%((t-s)/1000),M.get(g,(g,'?'))[1],'at',pos,'bore surge' if x else '','last 6 s',[(sp,round(v/1e3)) for sp,v in top])
    print(dict(tot))
