import json,sqlite3,collections,statistics as st
ALL=(("dd",(3,5)),("df",(2,3)),("dn",(3,)),("de",(4,5,7)))
def load(sets=ALL):
    P={}
    for db,runs in sets:
        c=sqlite3.connect(f"file:{db}.sqlite?mode=ro",uri=True)
        for r in runs:
            for t,p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone') or type='wipe') order by id",(r,)):
                p=json.loads(p); g=p.get('group')
                if not g: continue
                k=(db,r,g); x=P.setdefault(k,dict(start=None,level=None,rows=[]))
                if p.get('result')=='running' and x['start'] is None: x['start'],x['level'],x['holder']=t,p.get('level'),p.get('holder','')[-2:]
                x['rows'].append((t,p))
    return {k:v for k,v in P.items() if v['start'] and v['level']==24}
