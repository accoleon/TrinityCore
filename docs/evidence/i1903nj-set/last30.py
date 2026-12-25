"""Damage of each member in the first gather's last 30 s (the end: 90 % of the damage to the creatures first struck before second 50 is dealt), ours beside the log, k a second; the creatures struck in it, and its largest spells.
uv run --with click python last30.py <archive> <run>"""
import sys,sqlite3,collections,math
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
def last(rows):
    """rows: t, member, creature, spell, amount"""
    rows=sorted(rows); first={}
    for t,m,u,s,a in rows: first.setdefault(u,t)
    G={u for u,t in first.items() if t<50}; mine=[r for r in rows if r[2] in G]; tot=sum(r[4] for r in mine); acc=0; end=0
    for r in mine:
        acc+=r[4]
        if acc>=.9*tot: end=r[0]; break
    w=[r for r in rows if end-30<=r[0]<=end]; by=collections.Counter(); sp=collections.Counter(); per=collections.defaultdict(set)
    for t,m,u,s,a in w: by[m]+=a; sp[(m,s)]+=a; per[int(t)].add(u)
    return end,{m:v/30e3 for m,v in by.items()},{k:v/30e3 for k,v in sp.items()},sum(map(len,per.values()))/30,len(G)
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); run=int(sys.argv[2]); cols=[r[1] for r in c.execute('pragma table_info(damage_done)')]
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); roles={p:q for q in ('tank','healer','dps') for p in x.by_role(q)}; O=x.owner(); own=lambda e:e['sourceID'] if e['sourceID'] in roles else (O.get(e['sourceID']) if isinstance(O,dict) else O(e['sourceID']))
    rows=[(x.fs(e['timestamp']),own(e),(e['targetID'],e.get('targetInstance',0)),e.get('abilityGameID'),e.get('amount',0)+e.get('absorbed',0)) for e in x.events('DamageDone','Friendlies',0,200,check=False)]
    end,by,sp,n,g=last([q for q in rows if q[1] in roles]); print(f"log {r} end {end:4.0f} creatures {g} struck a second {n:4.1f} total {sum(by.values()):5.0f} | "+' '.join(f"{roles[m]}:{v:.0f}" for m,v in sorted(by.items(),key=lambda q:(roles[q[0]],-q[1])))); 
    top=lambda sp:', '.join(f"{k[1]} {v:.0f}" for k,v in sorted(sp.items(),key=lambda q:-q[1])[:9]); print('     top',top(sp))
    for k,inst,s0 in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=?',(run,'log-'+r)).fetchall():
        M={a:b for a,b in c.execute('select guid,role from keystone_member where keystone_run=?',(k,))}
        rows=[((t-s0)/1000,m,u,s,a or 0) for t,m,u,s,a in c.execute('select t,guid,target,spell,amount from damage_done where run_id=? and instance_id=? and t between ? and ?',(run,inst,s0,s0+200000)) if m in M]
        end,by,sp,n,g=last(rows); print(f"  ours {inst:3d} end {end:4.0f} creatures {g} struck a second {n:4.1f} total {sum(by.values()):5.0f} | "+' '.join(f"{M[m]}:{v:.0f}" for m,v in sorted(by.items(),key=lambda q:(M[q[0]],-q[1])))); print('     top',top(sp))
