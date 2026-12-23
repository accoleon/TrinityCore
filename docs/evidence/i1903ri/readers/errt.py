import sys,sqlite3,json; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl')
J='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
for t in('qr','qz'):
    db=sqlite3.connect(f'file:{J}{t}.sqlite?mode=ro',uri=True)
    for k,x in S.items():
        if k[:2]!=t: continue
        g=next(q for q,v in x.s['members'].items() if v[0]=='Subtlety'); s0=x.s['start']
        a=[(round((q-s0)/1000),json.loads(p)) for q,p in db.execute("select t,payload from event where run_id=2 and guid=? and feature='encounter' and type='move_ability' and t<?",(g,s0+75000))]
        u=[round((q-s0)/1000) for q,p in db.execute("select t,payload from event where run_id=2 and guid=? and feature='boon' and type='use' and t<? and payload like '%\"used\"%'",(g,s0+75000))]
        o=[round((q-s0)/1000) for q,p in db.execute("select t,payload from event where run_id=2 and guid=? and feature='controller' and type='order' and t<? and payload like '%\"boon\"%' and payload like '%issued%'",(g,s0+75000))]
        print(k,'ordered',o,'used',u,'speed',[(q,p.get('name'),p.get('why'),round(p.get('walk_yd') or 0)) for q,p in a if p.get('result')=='ok'])
