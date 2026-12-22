#!/usr/bin/env python3
"""next.py DB:RUN[,RUN] ...: for the orders closed without a hit after 0.4-5 s, the order the member got next (within 0.1 s)."""
import sys,sqlite3,json,re; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from orders import load
import collections as C
for a in sys.argv[1:]:
    n,O=load(a); path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True)
    last={}
    for t,r,p in db.execute(f"select t,run_id,payload from event where run_id in ({runs}) and map=2825 and subsystem='Group' and type='kill'"):
        q=json.loads(p); m=re.search(r'-([0-9A-F]+)$',q['guid']); last.setdefault((r,q['instance_id'] if 'instance_id' in q else 0,int(m[1],16)),t)
    nxt=C.defaultdict(list)
    for o in O: nxt[o['run'],o['party'],o['bot']].append(o)
    c=C.Counter()
    for k,v in nxt.items():
        for i,o in enumerate(v):
            if o['state']!='missed' or o['role']=='hold': continue
            d=(o['end']-o['t0'])/1000
            if not .4<=d<=5: continue
            died=any(r==o['run'] and g==o['guid'] and abs(t-o['end'])<900 for (r,_,g),t in last.items() if g==o['guid'])
            nx=v[i+1] if i+1<len(v) else None
            to='died' if died else 'none' if not nx or nx['t0']-o['end']>100 else ('->same' if nx['guid']==o['guid'] else '->'+nx['name']+' '+nx['role'])
            c[o['name']+' '+o['role']+' '+to]+=1
    print(n); 
    for k,x in c.most_common(16): print('   ',x,k)
