import json,collections as C
N={246404:'Nal',245145:'Beasttamer',245190:'Saberfang',245139:'Mystic',245146:'Warbringer',245143:'Totemcaller'}
for nm,f in(('+21','/tmp/qy/ref21.json'),('+24','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json')):
    R=json.load(open(f)); b=[x[0] for x in R['done'] if x[2]==246404]; a,z=min(b),max(b); print(nm,'Nalorakk %.0f-%.0f'%(a,z), 'player boss dmg %.0fM'%(sum(x[5] for x in R['done'] if x[2]==246404)/1e6))
    U=C.defaultdict(list)
    for t,sp,npc,key,s,am in R['done']:
        if npc in N and npc!=246404 and a-90<=t<=z: U[npc,key].append((t-a,sp,am))
    for (n,k),v in sorted(U.items(),key=lambda x:x[1][0][0]):
        c=C.Counter(); 
        for x in v:
            if x[0]>=0: c[x[1][:4]]+=x[2]/1e6
        print('  ',N[n],k,'%.0f..%.0f'%(v[0][0],v[-1][0]),'before %.1fM'%(sum(x[2] for x in v if x[0]<0)/1e6),{q:round(w,1) for q,w in c.items()},[round(sum(x[2] for x in v if q<=x[0]<q+20)/1e6,1) for q in range(0,140,20)])
    T=C.defaultdict(list)
    for x in R['taken']:
        if x[2]==245145 and a-30<=x[0]<=z+1: T[x[1]].append((round(x[0]-a),x[3],x[4]/(x[7] or 9e5)))
    for sp,v in T.items(): print('   shot',sp,len(v),'last',v[-1][0],'health',round(sum(x[2] for x in v),2), C.Counter(x[1] for x in v))
    bd=[(x[0]-a,x[5]) for x in R['done'] if x[2]==246404]; print('   boss dmg by 20 s',[round(sum(m for t,m in bd if q<=t<q+20)/1e6,1) for q in range(0,260,20)])
    print('   Beasttamer casts',C.Counter((x[2],x[3]) for x in R['enemy'] if x[1]==245145 and a-30<=x[0]<=z))
