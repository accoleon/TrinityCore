"""other_dps of the creatures of the first two gathers at +20: what the members beside the tank take from one living creature a second (after armor, absorbed included), seven logs, second 0 to 260."""
import sys,statistics; src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
import collections
A=collections.defaultdict(list)
for r in sys.argv[1:]:
    x=ref(r); tank=x.by_role('tank')[0]; act=x.master()[0]; pl=set(p for role in ('tank','healer','dps') for p in x.by_role(role))
    life=collections.defaultdict(list)
    for e in x.events('DamageDone','Friendlies',0,260,check=False):
        if e.get('resourceActor')==2 and e.get('maxHitPoints',0)>1e6: life[(e['targetID'],e.get('targetInstance',0))].append(e['timestamp']/1000)
    sec=collections.Counter(); oth=collections.Counter()
    for k,v in life.items(): sec[act.get(k[0],{}).get('gameID')]+=max(v)-min(v)
    for e in x.events('DamageTaken','Friendlies',0,260,check=False):
        if e.get('targetID') in pl and e['targetID']!=tank and e.get('type')=='damage': oth[act.get(e.get('sourceID'),{}).get('gameID')]+=e.get('amount',0)+e.get('absorbed',0)
    for e,s in sec.items():
        if s>40: A[e].append((oth[e]/s,s))
for e,v in sorted(A.items(),key=lambda q:-len(q[1])): print(e,'logs',len(v),'median',round(statistics.median(a for a,_ in v)),'range',round(min(v)[0]),round(max(v)[0]),'creature-seconds',round(sum(s for _,s in v)),'row scaled',round(raw.get(e,(0,0,0))[2]) if 'raw' in globals() else '')
