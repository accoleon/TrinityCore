import sqlite3,json,math,sys
d=sqlite3.connect('file:../bots-events.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
SP={268:'Tank',62:'Mage',65:'Heal',266:'Lock',261:'Rogue'}
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for k in map(int,sys.argv[1].split(',')):
    i,st=d.execute('select instance_id,started_ms from keystone_run where run_id=? and id=?',(rn,k)).fetchone()
    who={n:SP[s] for n,s in d.execute('select name,spec from keystone_member where keystone_run=?',(k,))}; gu={g:SP[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
    R=[]
    for t,g,ty,f,p in d.execute("select t,guid,type,feature,payload from event_row where run_id=? and t between ? and ? and (payload like '%%241814%%') and (feature='controller' or (guid in (%s) and feature in('target','engage','escort')))"%','.join(map(str,gu)),(rn,st+38000,st+float(sys.argv[2])*1000)):
        j=json.loads(p)
        if ty=='order' and j['bot'] in who: R.append((t,f"order {who[j['bot']]} {j['kind']} {j.get('role','')} {j['spell']} {j['state']} {j['reason']} rank {j.get('rank')} step_in {j.get('step_in')} due {j.get('due_in_ms')}"))
        elif ty!='order' and any(n in p for n in who): R.append((t,ty+' '+' '.join(f'{a}={j[a]}' for a in j if a in('why','spell','danger','end_in_ms','reason','what','aided','noescort'))))
        elif ty!='order' and j.get('instance_id')==i: R.append((t,ty+' '+str({a:j[a] for a in j if a not in('group','party')})))
    for t,x in sorted(R): print(k,round((t-st)/1000,1),x[:260])
    for s in range(42,int(float(sys.argv[2])),4):
        q={gu[g]:(x/100,y/100) for g,x,y in d.execute('select guid,x,y from member_sample where run_id=? and instance_id=? and t between ? and ? group by guid',(rn,i,st+s*1000,st+s*1000+1000)) if g in gu}
        print(k,s,'to (4307,-5178):',{w:round(math.hypot(v[0]-4307,v[1]+5178)) for w,v in q.items()})
