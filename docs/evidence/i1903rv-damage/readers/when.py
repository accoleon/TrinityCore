from lib import *; import json, statistics as S
def g(P):
    out={}
    for t,p in P.d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' and json_extract(payload,'$.result')='decide' order by t",(P.run,P.inst)):
        d=json.loads(p); out.setdefault(d['chain'],round((t-P.st)/1000))
    e={}
    for b,en,u in P.d.execute("select begin_ms,end_ms,u.entry from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and boss=1 order by begin_ms",(P.run,P.inst)):
        if u==241812 and 'b' not in e: e={'b':round((b-P.st)/1000),'e':round(((en or 0)-P.st)/1000) if en else None}
    f=P.d.execute("select max(json_extract(payload,'$.forces')) from event_row where run_id=? and instance_id=? and feature='run' and type='keystone_forces' and t<=?",(P.run,P.inst,P.st+620000)).fetchone()[0]
    return out,e,f
for route,chs,ps in (('blood',(1060,1100,1160),(J+'qt.sqlite',J+'rh.sqlite','/tmp/rv/rv.sqlite')),('log-24460440',(11080,11130,11190),('/tmp/rv/rm.sqlite','/tmp/rv/rv.sqlite')),('log-23320902',(12080,12120,12170),('/tmp/rv/rm.sqlite','/tmp/rv/rv.sqlite')),('log-24953478',(9070,9120,9180),('/tmp/rv/rm.sqlite','/tmp/rv/rv.sqlite'))):
    for p in ps:
        R=[g(P) for P in ours(p,route)]
        print(route,p.split('/')[-1][:-7],' '.join('gather %d %s'%(c,[r[0].get(c) for r in R]) for c in chs),'boss',[(r[1].get('b'),r[1].get('e')) for r in R],'forces at 620',[r[2] for r in R])
        a=[r[0][chs[2]]-r[0][chs[1]] for r in R if chs[2] in r[0] and chs[1] in r[0]]
        if a: print('     from gather %d to %d: median %d s'%(chs[1],chs[2],S.median(a)),sorted(a))
