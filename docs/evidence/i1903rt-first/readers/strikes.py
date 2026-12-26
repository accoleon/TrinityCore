"""strikes.py DB T0 T1 [KEYSTONE]: what each dealer strikes by the controller's orders in the first gather. usage: python3 strikes.py a.sqlite 35 110 1"""
import sqlite3,sys,collections as C,json
p,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); only=[int(x) for x in sys.argv[4:]]
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}; EN={245855:'Spirit',241808:'Tender',241813:'Gatherer',241814:'Striker',241816:'Matriarch'}
for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440'",(rn,)).fetchall():
    if only and k not in only: continue
    print('key',k)
    nm={n for n, in d.execute('select name from keystone_member where keystone_run=?',(k,))}
    for t,ty,pl in d.execute("select t,type,payload from event_row where run_id=? and t between ? and ? and type in('strike_order','stand_focus') order by t",(rn,st+a*1000,st+b*1000)):
        j=json.loads(pl)
        if j.get('instance_id')!=i and j.get('member') not in nm: continue
        print('  ',round((t-st)/1000,1),ty,SP.get(j.get('spec'),''),EN.get(j.get('entry'),j.get('entry')),{x:y for x,y in j.items() if x in('step','health_pct','spent_ms','reason','what','health','name','from','to')})
