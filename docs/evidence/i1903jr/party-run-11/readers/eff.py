import sys,sqlite3,json,collections as C
db,R=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot'))
K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(R,)):
    d=json.loads(p)
    if d['result']=='running' and g in n: K.setdefault(n[g][-2:],(t,d['level'],d['instance_id']))
A=C.defaultdict(C.Counter); KILL=C.defaultdict(set)
for s,(t0,lv,ins) in K.items():
    for g,x in n.items():
        if x[-2:]!=s or x[:4] not in ('Tufl','Tret','Saed','Viad'): continue
        for p, in c.execute("select payload from event where run_id=? and guid=? and feature='damage' and type in ('done','white','pet_white') and t between ? and ?",(R,g,t0,t0+2500000)):
            d=json.loads(p)
            A[lv][x[:4]+('e' if d.get('target_entry')==245567 else 'o')]+=d.get('amount',0)
for lv in (20,24):
    print('+%d share of damage on Starvation Effigy %%:'%lv,{m:round(100*A[lv][m+'e']/(A[lv][m+'e']+A[lv][m+'o'] or 1),1) for m in ('Viad','Tufl','Tret','Saed')},'total M',{m:round(A[lv][m+'e']/1e6) for m in ('Viad','Tufl','Tret','Saed')})
