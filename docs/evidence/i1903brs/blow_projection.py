import sqlite3,json,collections,statistics as S
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
R=collections.defaultdict(list)
for d in ('zaz','zba','zbb','zbc'):
    c=sqlite3.connect(f'file:{J}{d}.sqlite?mode=ro',uri=True)
    sp=dict(c.execute('select guid,spec from keystone_member'))
    for g,p in c.execute("select guid,payload from event_row where type='defensive_hit'"):
        try: j=json.loads(p)
        except Exception: continue
        if sp.get(g) in (250,268,104,66,581,73): continue
        ans='own' if j.get('orders') and j.get('order_state')=='landed' or j.get('own_standing') else 'cov' if j.get('covered') else 'bare'
        R[j['driver_spell'],ans].append((j['projected_pct'],j['lowest_pct'],j['died']))
for k,v in sorted(R.items(),key=lambda x:-len(x[1]))[:16]:
    neg=[x for x in v if x[0]<=0]
    q=lambda a:[round(x) for x in S.quantiles(a,n=10)][0::4] if len(a)>5 else a[:3]
    print(k,len(v),'proj',q([x[0] for x in v]),'low',q([x[1] for x in v]),'died',sum(x[2] for x in v),'| projected dead',len(neg),'low',q([x[1] for x in neg]),'died',sum(x[2] for x in neg))
