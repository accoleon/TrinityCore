from proj import *
UN[2]=[[G,G]]; UN[8]=[[T],[S]]
F=[f for d in ('dd','df','dn','de') for f in pickle.load(open(f'f_{d}.pkl','rb'))]
R=collections.defaultdict(list)
for f in F:
    d=f['d']; n=d['chosen']-(1 if d['patrols'] else 0); cs=comps(d['route_pulls'],n)
    if not cs: continue
    seen=collections.Counter(); ts=[]
    for (m,e,q,s),v in f['dmg'].items():
        seen[e]+=v
        if e==H and v>1e4: ts.append(s)
    c=max(cs,key=lambda c:sum(seen[e]>3e4 for e in set(c))-sum(seen[e]<=3e4 for e in set(c)))
    R[tuple(c),H not in c and bool(ts)].append((f,min(ts) if ts else None))
if __name__=='__main__':
    for cp in (0,): print('comp|join|n|nonkill|deaths| pass share at cap 120 140 160 180 200 220')
    for (c,j),l in sorted(R.items(),key=lambda x:-len(x[1])):
        if len(l)<3: continue
        row=[]
        for cap in (120,140,160,180,200,220):
            ok=0
            for f,t in l:
                d=f['d'];mem=[m.split(':') for m in d['members'].split()];oth=[m for m in mem if m[1]!='t']; inc=[float(m[2][:-1])+.01 for m in oth]
                sh={m[0]:i/sum(inc) for m,i in zip(oth,inc)}
                k,s,w=project(list(c),d['d1'],d['aoe_exp'],d['lust'],d['proj_draw_s'],d['tank_reach'],d['other_reach'],cap*1e3,sh,1.4657e6,1.4657e6,join=[(H,t)] if j else ())
                ok+=s is None and k is not None
            row.append(round(ok/len(l),2))
        print(' '.join(f"{N[e]}x{k}" for e,k in collections.Counter(c).items()),'+SPIR' if j else '',len(l),sum(f['o']['outcome']!='kill' for f,_ in l),round(sum(len(f['deaths']) for f,_ in l)/len(l),2),*row,sep='|')
