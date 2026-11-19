import sqlite3,json,sys,collections
db=sqlite3.connect(sys.argv[1]); END=int(sys.argv[2]) if len(sys.argv)>2 else 10**18
q=lambda s,*a: db.execute(s,a).fetchall()
rows=q("select id,t,guid,subsystem,feature,type,payload from event where run_id=6 and t<=?",END)
P=lambda r: json.loads(r[6])
# guid->party via run enter
party={}
for r in rows:
    if r[4]=='run' and r[5]=='enter':
        p=P(r)
        if p.get('group'): party[r[2]]=p['group']
pulls=[r for r in rows if r[4]=='pull' and r[5]=='pull']
by=collections.defaultdict(lambda: collections.Counter())
for r in pulls:
    p=P(r); g=p['group']
    by[g][p['result']+(':'+p['reason'] if p.get('reason') else '')]+=1
for r in rows:
    if r[4]=='pull' and r[5]=='skip': by[party.get(r[2],'?')]['skip']+=1
    if r[4]=='pull' and r[5]=='kill': by[P(r)['group']]['kills']+=1
    if r[4]=='death' and r[5]=='died': by[party.get(r[2],'?')]['deaths']+=1
    if r[4]=='wipe' and r[5]=='wipe': by[P(r).get('group','?')]['wipes']+=1
for g in sorted(by): print(g,dict(by[g]))
tot=collections.Counter()
for g in by: tot.update(by[g])
print('POOLED',dict(tot))
# acceptance
gu=[r for r in pulls if P(r)['result']=='gave_up']
print('gave_up',len(gu),'of pulling',sum(1 for r in pulls if P(r)['result']=='pulling'))
print('entry0',sum(1 for r in gu if not P(r).get('entry')))
# combat in 25s before: any Combat rotation engage/fight_end/ assist from a party member
comb=[r for r in rows if r[3]=='Combat' and r[4]=='rotation' and r[5] in('engage','fight_end','cast')]
mem=collections.defaultdict(set)
for g_,p_ in party.items(): mem[p_].add(g_)
bad=[]
for r in gu:
    p=P(r); g=p['group']
    n=[c for c in comb if c[2] in mem[g] and r[1]-25000<=c[1]<=r[1]]
    if n: bad.append((g,r[1],len(n)))
print('gave_up with party combat rows in prior 25s',len(bad),bad)
for r in gu: print(r[1],P(r))
