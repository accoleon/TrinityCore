# per party: seconds after begin / stand when each pack creature first fights, pack near tank by stand_pack rows, tank min hp, deaths, outlaw min hp
import pickle,sys
for f in sys.argv[1:]:
    P=pickle.load(open(f,'rb'))
    for s,p in sorted(P.items()):
        M=p['members'];tank=[g for g,v in M.items() if v=='Brew'][0];R=p['rows']
        w=lambda r:next((t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']==r and 0<t<70),None)
        b,rg,st=w('begin'),w('regroup'),w('stand')
        if not rg: print(s,'no regroup'); continue
        e=(st or rg+15)+30
        eng=sorted(round(t-b,1) for t,g,k,x,y,d in R if k=='pull.engaged' and b<=t<=e and d['in_pack'])
        near=[(round(t-(st or rg)),d['fighting'],d['near'],round(d['tank_hp_pct'])) for t,g,k,x,y,d in R if k=='pull.stand_pack' and rg-3<=t<=(st or rg)+16]
        hp={}
        for t,g,k,x,y,d in R:
            if k=='heal.done' and b<=t<=e and d.get('target_guid'):
                pass
            if k=='damage.taken' and b<=t<=e:
                h=d.get('hp_pct') or d.get('health_pct') or d.get('victim_hp_pct')
                if h is not None: hp[M[g]]=min(hp.get(M[g],100),h)
        dead=[(round(t-(st or rg),1),M[g]) for t,g,k,x,y,d in R if k=='death.died' and b<=t<=e]
        print(s,'joined',eng,'dead',dead,'minhp',{k:round(v) for k,v in hp.items()})
        print('   stand+s fight near hp:',' '.join(f"{a}:{x}/{y}@{z}" for a,x,y,z in near[::4]))
