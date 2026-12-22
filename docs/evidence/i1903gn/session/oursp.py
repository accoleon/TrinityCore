import sqlite3,json,collections as C,sys,statistics as st
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
ks={}
for t,p in c.execute("select t,payload from event where run_id=50 and subsystem='Group' and feature='run' and type='keystone'"):
    d=json.loads(p)
    if d['result']=='running': ks[d['instance_id']]=(d['level'],t)
SPEC={'Saed':'Feral','Tret':'Outlaw','Tufl':'Arms','Kuko':'Resto','Viad':'Brewmaster'}
names=dict(c.execute("select guid,name from bot")); inst={}
for g,p in c.execute("select guid,payload from event where run_id=50 and subsystem='Group' and feature='run' and type='enter'"):
    d=json.loads(p)
    if d.get('instance_id') in ks: inst[g]=d['instance_id']
rows=C.defaultdict(list)
for g,t,p in c.execute("select guid,t,payload from event where run_id=50 and subsystem='Combat' and feature='damage' and type='done'"):
    i=inst.get(g)
    if i is None or not 0<=t-ks[i][1]<700000: continue
    d=json.loads(p)
    if d.get('target_entry'): rows[i].append((t,g,d['spell'],d['target_entry'],d['target_guid'],d['amount'],d.get('killed'),d.get('kind')))
sn={}
for lv in(24,20):
    tot=C.defaultdict(C.Counter); ab=C.defaultdict(lambda:C.defaultdict(C.Counter)); sec=0; al=[]; casts=C.defaultdict(C.Counter); prim=C.defaultdict(lambda:C.defaultdict(C.Counter)); life=[]; aliveSec=0
    for i,R in rows.items():
        if ks[i][0]!=lv: continue
        sp={}
        for r in R:
            if r[3]==245855: q=sp.setdefault(r[4],[r[0],r[0]]); q[1]=max(q[1],r[0])
        W=[]
        for a,b in sorted(sp.values()):
            life.append((b-a)/1000)
            if W and a<=W[-1][1]: W[-1][1]=max(W[-1][1],b)
            else: W.append([a,b])
        inw=lambda t:any(a<=t<=b for a,b in W); s_=sum(b-a for a,b in W)/1000; sec+=s_
        A=C.defaultdict(set)
        for t,g,sp_,e,tg,am,k,kd in R:
            if not inw(t): continue
            s=SPEC.get(names[g][:4]); c_='Spirit' if e==245855 else 'Effigy' if e==245567 else 'rest'
            tot[s][c_]+=am; ab[s][c_][sp_ or kd]+=am; A[t//1000].add(tg)
        al+= [len(v) for v in A.values()]
        for g,j in inst.items():
            if j!=i: continue
            for t,p in c.execute("select t,payload from event where run_id=50 and guid=? and subsystem='Combat' and feature='rotation' and type in('cast_verified','cast_unverified')",(g,)):
                if inw(t):
                    d=json.loads(p); s=SPEC.get(names[g][:4]); casts[s][d['spell']]+=1
                    if d.get('target_entry',0)>0: prim[s][d['spell']]['Spirit' if d['target_entry']==245855 else 'Effigy' if d['target_entry']==245567 else 'rest']+=1
    print('== ours +%d'%lv,'party-seconds with a Spirit alive',round(sec),'enemies hit a second',round(st.mean(al),1),'Spirit life median',round(st.median(life),1))
    P=C.Counter()
    for s,q in tot.items(): P.update(q)
    for s,q in list(tot.items())+[('PARTY',P)]:
        z=sum(q.values()); print('  %-12s %5.0fk/s'%(s,z/sec/1e3),{k:'%.0f%%'%(100*q[k]/z) for k in('Spirit','Effigy','rest')})
    if lv==24:
        for s in casts:
            if s=='Resto': continue
            print('  --',s,'casts/min:',', '.join('%s %.1f'%(n,v*60/sec) for n,v in casts[s].most_common(18)))
            print('     cast targets',{n:dict(v) for n,v in sorted(prim[s].items(),key=lambda z:-sum(z[1].values()))[:9]})
            z=sum(ab[s]['Spirit'].values()); print('     damage on Spirit',', '.join('%s %.0f%%'%(n,100*v/z) for n,v in ab[s]['Spirit'].most_common(9)))
