import sqlite3,json,collections as C,sys,statistics as st
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
ks={}
for t,p in c.execute("select t,payload from event where run_id=50 and subsystem='Group' and feature='run' and type='keystone'"):
    d=json.loads(p)
    if d['result']=='running' and d['level']==24: ks[d['instance_id']]=t
SP={'Saed':'Outlaw','Tret':'Arms','Tufl':'Feral','Kuko':'Resto','Viad':'Brewmaster'}; nb=dict(c.execute("select guid,name from bot")); nm=json.load(open('names.json')); inst={}
for g,p in c.execute("select guid,payload from event where run_id=50 and subsystem='Group' and feature='run' and type='enter'"):
    d=json.loads(p)
    if d.get('instance_id') in ks: inst[g]=d['instance_id']
R=C.defaultdict(list)
for g,i in inst.items():
    for t,p in c.execute("select t,payload from event where run_id=50 and guid=? and subsystem='Combat' and feature='damage' and type='done' and t between ? and ?",(g,ks[i],ks[i]+130000)):
        d=json.loads(p)
        if d.get('target_entry'): R[i].append((t,g,d['target_entry'],d['target_guid'],d['amount'],d['killed']))
for i,rows in sorted(R.items()):
    sp=[r[0] for r in rows if r[2]==245855]
    if not sp: print(i,'no Spirit in 130 s'); continue
    t0=min(sp); kd=[r[0] for r in rows if r[2]==245855 and r[5]]
    for a,b in((0,17),(17,34),(0,34)):
        tot=C.defaultdict(C.Counter); al=C.defaultdict(set)
        for t,g,e,tg,am,k in rows:
            x=(t-t0)/1000
            if a<=x<b: tot[SP[nb[g][:4]]]['Spirit' if e==245855 else 'x']+=am; al[int(x)].add(tg)
        P=sum(sum(q.values()) for q in tot.values()); PS=sum(q['Spirit'] for q in tot.values())
        print('party',i,'window',a,b,'enemies/s',round(st.mean(len(v) for v in al.values()),1),'party %.0fk/s, Spirit %.0f%% = %.0fk/s'%(P/(b-a)/1e3,100*PS/P,PS/(b-a)/1e3),{s:'%.0fk %.0f%%'%(sum(q.values())/(b-a)/1e3,100*q['Spirit']/max(1,sum(q.values()))) for s,q in tot.items()} if b-a==34 else '')
    print('   Spirit first hit',(t0-ks[i])/1000,'dead after',[(k-t0)/1000 for k in kd])
    if i in(2,8):
        for g,j in inst.items():
            s=SP[nb[g][:4]]
            if j!=i or s=='Resto': continue
            q=[]
            for t,p in c.execute("select t,payload from event where run_id=50 and guid=? and subsystem='Combat' and feature in('rotation','cooldown') and type in('cast_verified','cast_unverified') and t between ? and ?",(g,t0-4000,t0+34000)):
                d=json.loads(p); e=d.get('target_entry',0); q.append('%.0f %s%s'%((t-t0)/1000,nm.get(str(d['spell'])) or d['spell'],'>Spirit' if e==245855 else '>Effigy' if e==245567 else '>'+d.get('target','')[:9] if e else ''))
            print('  SEQ',i,s,' | '.join(q))
