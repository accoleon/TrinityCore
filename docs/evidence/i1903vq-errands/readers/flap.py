"""flap.py ARCHIVE...: gate errands lost to a creature (closed as busy) and how soon the member, or another, was sent to the same spawn again in the same fight; the item strikes and casts of members on an errand beyond 30 yd"""
import sys,json,sqlite3
from collections import Counter,defaultdict
tot=Counter(); worst=Counter()
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); last={}; seen=set()
    for t,g,i,p in c.execute("select t,guid,instance_id,payload from event_row where feature='controller' and type='order' order by t"):
        if '"kind":"gate"' not in p: continue
        p=json.loads(p)
        if p.get('step')!='use': continue
        k=(i,p['spawn'])
        if p['state']=='cancelled' and p['reason']=='busy': tot['lost']+=1; last[k]=(t,g)
        elif p['state']=='issued' and k in last and t-last[k][0]<=5000:
            tot['sent again within 5 s, '+('same' if last[k][1]==g else 'another')]+=1; worst[f[:2],i]+=1; del last[k]
print(dict(tot),'keys',len(worst),'most',worst.most_common(6))
