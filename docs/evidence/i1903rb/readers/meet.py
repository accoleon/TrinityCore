"""meet.py: pool ticks 1297701 and Feast of Misery ticks 1238725 on one member within 1 s of each other: members, seconds, health; the same in the two logs"""
import json; from lib import *
def go(n,ev):
    m=C.defaultdict(lambda:C.defaultdict(float))
    for t,who,sp,h in ev: m[who,int(t)][sp]+=h
    q=[(w,s,v[1297701],v[1238725]+m.get((w,s+1),{}).get(1238725,0)*0) for (w,s),v in m.items() if v.get(1297701) and v.get(1238725)]
    ep=[]
    for w,s,a,b in sorted(q):
        if ep and ep[-1][0]==w and s-ep[-1][2]<=3: ep[-1][2]=s; ep[-1][3]+=a; ep[-1][4]+=b
        else: ep.append([w,s,s,a,b])
    print(n,'members met',len(ep),'member-seconds',len(q),'health',round(sum(x[2]+x[3] for x in q),2),[(x[0],x[1],round(x[3]+x[4],2)) for x in ep])
for s,k in KEYS:
    P=load(s,k); go(f'{s} {k} +{P["lv"]}',[(e[0],P['mem'][e[1]],e[4].get('spell'),e[4].get('health_removed',0)/max(1,e[4].get('max_hp',1))) for e in P['ev'] if e[2]=='damage' and e[3]=='taken' and e[0]<3000])
for nm,f in(('+21','/tmp/qy/ref21.json'),('+24','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json')):
    R=json.load(open(f)); go('log '+nm,[(x[0],x[1],x[3],x[4]/(x[7] or 9e5)) for x in R['taken']])
    print('   Feast casts begun',sum(1 for x in R['enemy'] if x[2]==1238687 and x[3]=='begincast'),'done',sum(1 for x in R['enemy'] if x[2]==1238687 and x[3]=='cast'),[round(x[0]) for x in R['enemy'] if x[2]==1238687][:30])
