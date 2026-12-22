"""Per Effigy of our +24 parties: one record with its summon, casts, damage, orders, the party around it; pickled for the tables."""
import sqlite3,json,collections,pickle,bisect,math,sys
OUT={}
for d in sys.argv[1:] or ['dd','df','dg','dn']:
    c=sqlite3.connect(f'../scratch/{d}.sqlite')
    bots={g:(n,cl) for g,n,cl in c.execute("select guid,name,class from bot")}; g2={n:g for g,(n,cl) in bots.items()}
    lev={}
    for r,t,p in c.execute("select run_id,t,payload from event where subsystem='Group' and feature='run' and type='keystone' and payload like '%running%' order by t"):
        p=json.loads(p); lev.setdefault((r,p['holder'][-2:]),[]).append((t,p['level']))
    P24={k for k,v in lev.items() if any(l==24 for t,l in v)}
    J=lambda q,*a:((*x[:-1],json.loads(x[-1])) for x in c.execute(q,a))
    inst=collections.defaultdict(list) # (run,inst)->[(t,party)]
    casts=[]
    for r,t,p in J("select run_id,t,payload from event where subsystem='Combat' and feature='timeline' and type='enemy_cast_begin' and (payload like '%:1238801,%' or payload like '%:1238760,%' or payload like '%:1238687,%') order by t"):
        if p.get('nearest'): inst[(r,p['instance_id'])].append((t,p['nearest'][-2:]))
        casts.append((r,t,'b',p))
    for r,t,p in J("select run_id,t,payload from event where subsystem='Combat' and feature='timeline' and type='enemy_cast' and (payload like '%:1238801,%' or payload like '%:1238760,%' or payload like '%:1238687,%') order by t"): casts.append((r,t,'c',p))
    def party(r,i,t):
        v=inst.get((r,i)); return min(v,key=lambda z:abs(z[0]-t))[1] if v else None
    B=collections.defaultdict(list);C=collections.defaultdict(list);SB=collections.defaultdict(list);SC=collections.defaultdict(list);sp=collections.defaultdict(list)
    for r,t,k,p in casts:
        pa=party(r,p['instance_id'],t); K=(r,pa,p['caster_guid'])
        if p['spell']==1238801: (B if k=='b' else C)[K].append((t,p))
        elif p['spell']==1238760: (SB if k=='b' else SC)[(r,pa)].append((t,p['caster_guid'],p))
    dm=collections.defaultdict(list);sdead=collections.defaultdict(list);shit=collections.defaultdict(list);other=collections.defaultdict(list)
    for r,g,t,x,y,p in J("select run_id,guid,t,x,y,payload from event where subsystem='Combat' and feature='damage' and type='done' order by t"):
        if g not in bots: continue
        pa=bots[g][0][-2:]
        if (r,pa) not in P24: continue
        e=p['target_entry']; gg=int(p['target_guid'].rsplit('-',1)[1],16)
        if e==245567: dm[(r,pa,gg)].append((t,g,p['spell'],p['amount'],p['killed'],x,y))
        else:
            other[(r,pa)].append((t,g,e,gg,p['amount'],p['killed'],x,y))
            if e==245855 and p['killed']: sdead[(r,pa)].append((t,gg))
    dead=collections.defaultdict(list);pos=collections.defaultdict(list)
    for r,g,t,x,y,p in J("select run_id,guid,t,x,y,payload from event where subsystem='Combat' and feature='damage' and type='taken' order by t"):
        if g in bots and (r,bots[g][0][-2:]) in P24:
            pos[(r,g)].append((t,x,y,p.get('max_hp')))
            if p['killed']: dead[(r,bots[g][0][-2:])].append((t,g))
    orders=collections.defaultdict(list); bo=collections.defaultdict(list)
    for r,t,p in J("select run_id,t,payload from event where subsystem='Group' and feature='controller' and type='order' and payload like '%\"kind\":\"target\"%' order by t"):
        if (r,p['bot'][-2:]) in P24: orders[(r,p['bot'][-2:])].append((t,g2.get(p['bot']),p))
    E=[]
    for K in set(dm)|set(B):
        if K[:2] not in P24: continue
        E.append(dict(set=d,run=K[0],party=K[1],guid=K[2],b=[(t,p['caster_x'],p['caster_y'],p.get('nearest_yd'),p.get('victim')) for t,p in B[K]],c=[t for t,p in C[K]],dm=dm[K]))
    OUT[d]=dict(E=E,SB={k:[(t,g,p.get('caster_x'),p.get('caster_y'),p.get('nearest_yd')) for t,g,p in v] for k,v in SB.items()},SC={k:[(t,g) for t,g,p in v] for k,v in SC.items()},sdead=dict(sdead),dead=dict(dead),other=dict(other),pos=dict(pos),orders=dict(orders),bots=bots,lev=lev)
    print(d,'parties',len(P24),'Effigies',len(E),'Spirit deaths',sum(map(len,sdead.values())),'orders',sum(map(len,orders.values())),flush=True)
pickle.dump(OUT,open('../scratch/ours.pkl','wb'))
