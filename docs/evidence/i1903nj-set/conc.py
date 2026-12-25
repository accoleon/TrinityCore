"""Seconds to 260 with n members (no tank) bleeding of Razor Dive at once, and deaths while n bleed; share of the damage the members take when 2 or more bleed. Logs, then ours."""
import sys,collections,sqlite3
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
DB,RUN=sys.argv[1],int(sys.argv[2])
def show(tag,ticks,dead):
    n=collections.Counter()
    S=collections.defaultdict(set)
    for m,v in ticks.items():
        for t in v: S[int(t)].add(m)
    for s in S: n[len(S[s])]+=1
    print(f"{tag:26s} seconds with 1..4 bleeding {[n[i] for i in range(1,5)]} | deaths by number bleeding in the 3 s before {sorted(max(len(S[int(d)-i]) for i in range(3)) for d in dead)}")
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); tank=x.by_role('tank')[0]; ev=collections.defaultdict(list)
    for e in x.events('DamageTaken','Friendlies',0,260,check=False):
        if e.get('abilityGameID')==1238439 and e['targetID']!=tank: ev[e['targetID']].append(x.fs(e['timestamp']))
    show('log '+r,ev,[])
c=sqlite3.connect('file:%s?mode=ro'%DB,uri=True)
for rt,inst,s0,k in c.execute('select route,instance_id,started_ms,id from keystone_run where run_id=? order by 1',(RUN,)).fetchall():
    M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(k,))}; ev=collections.defaultdict(list)
    for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1238439 and t<?',(RUN,inst,s0+260000)):
        if M.get(g)!='tank': ev[g].append((t-s0)/1000)
    dead=[(t-s0)/1000 for t,g in c.execute("select t,guid from event_row where run_id=? and feature='death' and type='died' and instance_id=? and t<?",(RUN,inst,s0+260000)) if M.get(g) not in (None,'tank')]
    show('ours '+rt+' i%d'%inst,ev,dead)
