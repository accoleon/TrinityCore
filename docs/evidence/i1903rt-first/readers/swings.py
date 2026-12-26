"""swings.py DB...: the tank's melee swings by creature in the first gather, 20 to 115 s: landed, avoided, mean before and after mitigation; its Stagger; blows on the others. usage: python3 swings.py a.sqlite"""
import sqlite3,sys,collections as C,os
A=C.defaultdict(list); n=0; per=C.defaultdict(C.Counter); O=C.Counter()
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    un={r[0]:r[1] for r in d.execute('select id,name from unit')}
    for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and level=20 and route='log-24460440'",(rn,)).fetchall():
        n+=1; tk,=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(k,)).fetchone(); tot=C.Counter()
        for so,s,o,orig,hr,ab in d.execute('select source,spell,outcome,original,health_removed,absorbed from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ?',(rn,i,tk,st+20000,st+100000)):
            v=(hr or 0)+(ab or 0)
            if s==0: A[un.get(so)].append((o,orig or 0,v)); O[o]+=1; tot['swings']+=1; tot['landed']+=v>0; tot['melee']+=v
            elif s==124255: tot['stagger']+=hr or 0
        per[os.path.basename(p)[:2],k]=tot
print('keys',n,dict(O)); 
for u,v in sorted(A.items(),key=lambda x:-len(x[1])):
    h=[x for x in v if x[2]>0]
    if h: print(f"{u} swings a key {len(v)/n:.0f}, landed {len(h)/len(v):.2f}, before mitigation {sum(x[1] for x in h)/len(h):.0f}, after {sum(x[2] for x in h)/len(h):.0f}")
for k,t in per.items(): print(k,{a:(round(b/1e6,1) if b>1000 else b) for a,b in t.items()})
