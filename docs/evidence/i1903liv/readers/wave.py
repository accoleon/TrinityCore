# every wave of every key: per totem life; per member the orders on it (issued->first strike), damage, melee gaps
from q import *
import collections
tot={u:v for u,v in units.items() if v[0]==272074}
by={v[2]:u for u,v in tot.items()}
for k in (sys.argv[1].split(',') if len(sys.argv)>1 else sorted(K)):
    i,t0=K[k]; ms=members(i,t0); q=','.join(map(str,ms))
    dmg=collections.defaultdict(list); seen=collections.OrderedDict()
    for t,u in c.execute("select t,unit from creature_sample where instance_id=? order by t",(i,)):
        if u in tot: seen.setdefault(u,[t,t]); seen[u][1]=t
    for t,g,u,a in c.execute(f"select t,guid,target,amount from damage_done where instance_id=? and guid in ({q}) order by t",(i,)):
        if u in tot: dmg[u].append((t,nm(g),a))
    ords=collections.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where instance_id=? and type='order' and payload like '%272074%' order by t",(i,)):
        d=json.loads(p)
        if d.get('kind')=='target' and d.get('state') in('accepted','refused','landed','missed','cancelled'): ords[d['target_guid']].append((t,nm(g) if g else '?',d['state'],d.get('why') or d.get('reason') or ''))
    hits=collections.Counter()
    last=0;n=0
    for u,(a,b) in sorted(seen.items(),key=lambda z:z[1][0]):
        d=dmg[u]; b=max([b]+[z[0] for z in d]) if not d else d[-1][0]
        if a-last>8000: n+=1; print(f"-- {k} wave {n} at {(a-t0)/1000:.0f}")
        last=a
        f=collections.OrderedDict(); s=collections.Counter()
        for t,w,am in d: f.setdefault(w,[t,t]); f[w][1]=t; s[w]+=am
        os=[]
        for t,w,st,why in ords[tot[u][2]]:
            if st in('accepted',): os.append(f"{w}@{(t-a)/1000:.1f}")
            elif st!='landed': os.append(f"{w}!{st}:{why}@{(t-a)/1000:.1f}")
        print(f"  #{tot[u][2]} {(b-a)/1000:4.1f}s | ord {' '.join(os[:9])} | "+' '.join(f"{w} {(x[0]-a)/1000:.1f}-{(x[1]-a)/1000:.1f} {s[w]*100/448872:.0f}%" for w,x in f.items()))
