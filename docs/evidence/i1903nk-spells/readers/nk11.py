from split import *
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24953478",cache); r=r[0] if isinstance(r,tuple) else r
R=refside("24953478",hi=1255); pl=r.players()
W={1236994:'potion',1297663:'Halazzi',1287772:'RuneCrit',1310414:'DevPower',1295899:'CritRit',1297664:'Akil',1307922:'VenMast',1295901:'MastRit',1297761:'Heart'}
E=[e for e in r.events("Buffs","Friendlies",-8,1255) if e.get('abilityGameID') in W]
for me,p in pl.items():
    on={}; st={}
    H=[h for h in R['hits'] if h[1]==me and h[2] not in(197568,1276960)]
    for e in E:
        if e['targetID']!=me: continue
        a=W[e['abilityGameID']]; t=r.fs(e['timestamp'])
        if e['type']=='applybuff': on[a]=1
        elif e['type'] in('applybuffstack','removebuffstack'): on[a]=e['stack']
        elif e['type']=='removebuff': on.pop(a,None)
        if a=='potion' and e['type']=='applybuff':
            c=lambda x,y:(lambda z:(round(100*sum(h[6] for h in z)/max(1,len(z))),len(z)))([h for h in H if x<=h[0]<y])
            print(p['spec'],round(t),'at use',dict(on),'crit before 30',c(t-30,t),'during',c(t,t+30),'after',c(t+30,t+60))
