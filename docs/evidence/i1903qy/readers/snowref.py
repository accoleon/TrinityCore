import json,collections as C
N={241869:'Avatar',241874:'Frostfang',241872:'Mauler',241911:'Rumbler',241876:'Revenant',250478:'Squall',246591:'Tomb?',244100:'Sentinel'}
for nm,f in(('+21','/tmp/qy/ref21.json'),('+24','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json')):
    R=json.load(open(f)); U={}
    for t,sp,npc,key,s,a in R['done']:
        if npc in N: u=U.setdefault((npc,key),[t,t,0]);u[1]=t;u[2]+=a
    print(nm)
    for (n,k),(a,b,h) in sorted(U.items(),key=lambda x:x[1][0]):
        p=min(R['tank'],key=lambda q:abs(q[0]-a)); print(f'  {a:.0f}-{b:.0f} {b-a:.0f}s {N[n]} {h/1e6:.1f}M tank {p[1]:.0f},{p[2]:.0f}')
