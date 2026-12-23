import sys,collections as C,json;sys.path.insert(0,'readers')
from mj import load
MINE={1234734,1234846}
hung=1238801
n=0;T=C.Counter()
for P in load('../../i1903qc/work/'+sys.argv[1]):
    m=P['mem'];ev=P['ev']
    for nm,a,b,res,h,i in P['enc']:
        if 'Hoard' not in nm: continue
        E=[e for e in ev if a-2<=e[0]<=(b or a)+3]
        lastk={}
        sup=[]
        for e in E:
            if e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
        dead=[(e[0],m[e[1]]) for e in E if e[2:4]==('death','died')]
        for e in E:
            if not(e[2:4]==('damage','taken') and e[4].get('killed') and e[4]['spell'] in MINE): continue
            t,g=e[0],e[1]; n+=1; q=e[4]
            W=[x for x in E if t-6<=x[0]<=t+.01 and x[1]==g and x[2:4]==('damage','taken')]
            hits=C.Counter()
            for x in W: hits[x[4]['spell']]+=(x[4]['health_removed'] or 0)/x[4]['max_hp']*100
            throws=[round(x[0]-t,1) for x in W if x[4]['spell']==1234734]
            sp=[round(x[0]-t,1) for x in W if x[4]['spell']==1234846]
            hg=[round(x[0]-t) for x in E if t-26<=x[0]<=t and x[2]=='debuff' and str(hung) in json.dumps(x[4])]
            hc=[round(x[0]-t) for x in ev if t-26<=x[0]<=t and x[3]=='enemy_cast' and x[4].get('spell')==hung]
            others=sorted({(x[4]['source']) for x in E if x[2:4]==('damage','taken') and t-20<=x[0]<=t and x[4]['source_entry'] not in(241812,0) and x[4]['source']!=''})
            alive=[d for d in dead if d[0]<t-.05]
            heals=C.Counter()
            for x in E:
                if x[2:4]==('heal','done') and x[4].get('target_guid','').endswith('%08X'%g) and t-6<=x[0]<=t: heals[m[x[1]][:4]]+=x[4]['effective']/x[4]['target_max_hp']*100
            hp=q['hp']/q['max_hp']*100
            s=[x for x in sup if x<=t]; 
            print(f"\n#{n} {P['s']}+{P['lv']} enc{i} key {t:.1f} pull+{t-a:.1f} {m[g]} by {q['spell']} orig {q['original']/1e3:.0f}k dmg {q['damage']/1e3:.0f}k over {q['overkill']/1e3:.0f}k max {q['max_hp']/1e3:.0f}k set+{t-s[-1] if s else -1:.1f} (cast no {len(s)})")
            print('   health taken in 6 s (% max):',{k:round(v) for k,v in hits.most_common()},'throws at',throws,'spores at',sp,'healed',{k:round(v) for k,v in heals.items()})
            print('   hunger casts',hc,'debuff',hg,'; other enemies',others,'; dead before',[(round(d[0]-t,1),d[1][:4]) for d in alive])
            print('   path:',' '.join(f"{x[0]-t:.1f}:{x[4]['spell']}->{100*x[4]['hp']/x[4]['max_hp']:.0f}" for x in W))
