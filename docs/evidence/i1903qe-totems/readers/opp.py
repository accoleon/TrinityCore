import pickle,collections as C,math,bisect,sys
from log import q,key,REFS
W=C.defaultdict(lambda:[0,0,0,0,0]); imm=C.Counter()
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000; ab=d['ab']; P=d['pos']
    gid=lambda i:(act.get(i) or {}).get('gameID')
    cs={n:sorted(fs(e) for e in T['Casts','Enemies'] if e.get('abilityGameID')==c and e['type']=='cast') for n,c in ((248666,1246820),(272074,1309925))}
    dead={key(e,'target'):(fs(e),gid(e.get('targetID'))) for e in T['Deaths','Enemies'] if gid(e.get('targetID')) in cs}
    loc={}
    ev=[e for e in T['DamageDone','Friendlies'] if e['type']=='damage']
    for e in ev:
        if gid(e.get('targetID')) in cs and 'x' in e and e.get('resourceActor')==2: loc.setdefault(key(e,'target'),(e['x']/100,e['y']/100))
    spans=[]
    for k,(t,g) in dead.items():
        c=[u for u in cs[g] if u<=t]
        if c and t-c[-1]<40 and k in loc: spans.append((c[-1],t,k,g))
    ts=[fs(e) for e in ev]
    for a,b,k,g in spans:
        w=C.defaultdict(dict)
        for e in ev[bisect.bisect(ts,a+.15):bisect.bisect(ts,b+.01)]:
            sid=e.get('sourceID'); t=fs(e); w[sid,e.get('abilityGameID'),round(t,2)][key(e,'target')]=e
        X,Y=loc[k]
        for (sid,sp,t),tg in w.items():
            # creatures near the totem in the same wave
            near=[kk for kk,e in tg.items() if kk!=k and 'x' in e and e.get('resourceActor')==2 and math.hypot(e['x']/100-X,e['y']/100-Y)<=6]
            hit=k in tg; r=W[g,sp,ab.get(sp)]
            if len(tg)>=3 and (near or hit): r[0]+=1; r[1]+=hit; r[2]+=len(near)
            elif hit: r[3]+=1
            if hit and tg[k].get('hitType')==10: imm[g,ab.get(sp),len(tg)]+=1
for g in (248666,272074):
    print(g,'ability: waves of 3+ targets with a creature within 6 yd of the totem / waves that struck the totem / creatures within 6 yd struck / strikes in waves of 1-2')
    R=[(k,v) for k,v in W.items() if k[0]==g]
    for k,v in sorted(R,key=lambda z:-z[1][0])[:45]: print('  ',k[1],k[2],v[:4])
    print('  sum',[sum(v[i] for k,v in R) for i in range(4)])
print(imm)
