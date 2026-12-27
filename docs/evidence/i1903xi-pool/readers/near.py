"""near.py ARCHIVE...: the orders to stand near before the slam (need near): how many, how they ended, the yards walked, how far each member stands from the slam spot as the cast begins with and without one"""
import sqlite3,sys,json,math,collections,statistics as S
q=lambda v:(len(v),*[round(x,1) for x in (S.median(v),S.quantiles(v,n=10)[8],max(v))]) if len(v)>2 else v
for path in sys.argv[1:]:
    c=sqlite3.connect(f'file:{path}?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    o=collections.defaultdict(dict); who={}
    m=dict(c.execute('select guid,spec from keystone_member')); lab={250:'tank',65:'healer',71:'Arms',262:'Elemental',261:'Subtlety'}
    for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and feature='controller' and type='order' and payload like '%\"need\":\"near\"%' order by t",(run,)):
        p=json.loads(p); o[g,p['order_id']][p['state']]=(t,p.get('travel'),p.get('reason'),p.get('deadline_in_ms')); who[g,p['order_id']]=lab.get(m.get(g),'?')
    print(path.split('/')[-2],'orders',len(o),collections.Counter(who.values())); ends=collections.Counter()
    for k,v in o.items(): ends[who[k],'>'.join(v)]+=1
    print('  states',dict(ends)); print('  travel yd',q([v['issued'][1] for v in o.values() if 'issued' in v and v['issued'][1] is not None]))
    for k,v in o.items():
        if 'missed' in v or 'cancelled' in v or 'refused' in v: print('   ',who[k],{a:(b[1] and round(b[1],1),b[2]) for a,b in v.items()})
