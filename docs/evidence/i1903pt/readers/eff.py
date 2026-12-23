from plib import *
# focus on the Effigy with less than half of the pack near it: episodes
for k,P in sorted(PR.items()):
    ep=[]
    for r in P['sp']:
        if len(r[7])<8 or r[1]<0: continue
        w=[]
        for s in AR:
            m=P['m'][s];o=order(m,r[0]);p=pos(m,r[0])
            if o and p and o[1]['target']=='Starvation Effigy' and o[1]['role']=='focus':
                c=[u for u in r[7] if u[0]==o[1]['target_entry']]
                if not c: continue
                q=min(c,key=lambda u:d2(*p,u[1],u[2]));f=lambda x,y:sum(d2(x,y,u[1],u[2])<=8 for u in r[7])
                if f(q[1],q[2])*2<max(f(u[1],u[2]) for u in r[7]): w.append((s[:3],o[1]['order_id'],round(d2(q[1],q[2],r[4],r[5])),f(q[1],q[2]),max(f(u[1],u[2]) for u in r[7]),len(r[7]),q[3]))
        if w:
            if ep and r[0]-ep[-1][1]<3000 : ep[-1][1]=r[0];ep[-1][2].append(w)
            else: ep.append([r[0],r[0],[w]])
    for a,b,w in ep:
        print(k,int(a),'%.0fs'%((b-a)/1000),w[0],'...',w[-1])
        for t,p in db.execute("select t,payload from event where run_id=3 and feature='controller' and type='stand_focus' and t between ? and ? order by t",(a-15000,b)):
            j=json.loads(p)
            if j['instance_id']==P['inst']: print('      %.1f'%((t-a)/1000),{x:j[x] for x in('at_stand','summoners','kill_first_near','kill_first_away','tank')})
