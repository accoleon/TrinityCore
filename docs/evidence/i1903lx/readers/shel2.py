exec(open('/home/accoleon/wowmidnight-runtime/evidence/i1903lx/work/shel.py').read().split("S=C.Counter()")[0])
nm=dict(c.execute("select guid,class from bot"))
tg={(d['instance_id'],d['cycle']):g for t,g,d,x,y in H if d['tank']}
K=C.Counter();ex=[]
E={}
for r in c.execute("select 1"): pass
for t,g,d,x,y in H:
    if d['tank'] or nm[g] not in(1,4,11) or not d['fighting']: continue
    f=lambda g:[(json.loads(p)['target_guid'],json.loads(p)['target_entry']) for (p,) in c.execute("select payload from event where guid=? and t between ? and ? and feature='damage' and type='done' and payload like '%\"kind\":\"melee\"%'",(g,t,t+9000))]
    if len(f(g))>=3: continue
    tk=tg.get((d['instance_id'],d['cycle']))
    if not tk: continue
    v=c.execute("select payload from event where guid=? and t<=? and feature='target' and type='assist' and payload like '%\"what\":\"attack\"%' order by t desc limit 1",(g,t+500)).fetchone()
    tp=c.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t limit 1",(tk,t+3000,t+9000)).fetchone()
    mp=c.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t limit 1",(g,t+3000,t+9000)).fetchone()
    tt=C.Counter(f(tk)); 
    ye=round(math.dist(tp,mp)) if tp and mp else None
    K[('tank swings' if sum(tt.values())>=3 else 'tank no swings', d['victim'], tuple(sorted({e for _,e in tt})))]+=1
    ex.append(ye)
for k,v in K.most_common(25): print(v,k)
print('member to tank yd',sorted(z for z in ex if z is not None))
