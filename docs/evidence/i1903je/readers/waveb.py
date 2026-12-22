"""waveb.py DB RUN: per party of the ordinary map: forces over the keystone clock, deaths on it, to forces 134 or the party's last row"""
import sys,sqlite3,json,collections
db,run=sys.argv[1],int(sys.argv[2]); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
F=collections.defaultdict(list); K={}
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone_forces' order by t",(run,)):
    d=json.loads(p); F[d['instance_id']].append((round(d['elapsed_ms']/1000),d['forces'])); K.setdefault(d['instance_id'],t-d['elapsed_ms'])  # the first row: later ones add the death penalties
D=collections.defaultdict(list)
# a party's instance from its members' rows that carry one
own={}
for g,p in c.execute("select distinct guid,json_extract(payload,'$.instance_id') from event where run_id=? and feature='pull' and json_extract(payload,'$.instance_id')>0",(run,)): own[g]=p
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='death' and type='died' order by t",(run,)):
    d=json.loads(p)
    if d.get('map')==2825: D[own.get(g)].append((t,g))
for i in sorted(K):
    done=[s for s,f in F[i] if f>=134][:1]
    print('instance',i,'forces 134 at',done,'last',F[i][-1],'deaths',[(round((t-K[i])/1000),g) for t,g in D[i]])
print('deaths on the map without an instance',len(D.get(None,[])), 'now',max(t for t, in c.execute('select max(t) from event where run_id=?',(run,))) , K)
