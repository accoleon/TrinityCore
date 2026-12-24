import sqlite3,json,statistics as st,random
S={}
for n,run in (('lq15',4),('lq16',4),('lq17',4),('lq18',4),('w1',5)):
    q=sqlite3.connect(f"file:/tmp/i1903cn/{n}.sqlite?mode=ro",uri=True); L=[];K=[]
    for i,o,e in q.execute("select instance_id,opened_ms,ended_ms from encounter where run_id=? and encounter_id=3207 and result='kill'",(run,)).fetchall():
        K.append((e-o)/1000)
        for t,p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='power' and t between ? and ?",(run,i,e-3000,e+3000)):
            p=json.loads(p)
            if p['at']=='end' and p['mana_max']==250000 and p['power_type'] in('0',0): L.append(100*p['mana']/p['mana_max'])
    S[n]=(L,K); print(n,'healer mana % at the kill',sorted(map(round,L)),'median',round(st.median(L)) if L else None,'| kill s median',round(st.median(K)))
random.seed(1)
for j,name in ((0,'mana'),(1,'kill s')):
    a=S['w1'][j]; b=sum((S[k][j] for k in('lq15','lq16','lq17','lq18')),[]); d=st.mean(a)-st.mean(b); z=a+b; c=0
    for _ in range(20000):
        random.shuffle(z); c+=abs(st.mean(z[:len(a)])-st.mean(z[len(a):]))>=abs(d)
    print(name,'w1 mean %.1f sets %.1f difference %.1f, share of random splits as large %.3f'%(st.mean(a),st.mean(b),d,c/20000))
