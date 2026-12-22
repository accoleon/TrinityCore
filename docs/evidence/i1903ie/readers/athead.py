from lib import *
for r,R in(('r4',3),('r5',2)):
    c=connect('../%s.sqlite'%r);n,K=keys(c,R)
    for s in sorted(K):
        t0,lv,inst=K[s];M={g for g,x in n.items() if x[-2:]==s and x[:4] in SP};q=','.join(map(str,M))
        rows=[((t-t0)/1000,g,f+'.'+ty,J(p)) for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and t>? and guid in ({q}) and ((feature='pull' and type in('hold_spot','chain')) or (feature='death' and type='died')) order by t",(R,t0))]
        for i,(t,g,k,d) in enumerate(rows):
            if k=='pull.hold_spot' and d.get('at_head') and d['result']=='clear':
                nxt=[x for x in rows[i:i+60] if x[0]<=t+60]
                ch=[x[3]['result']+(':'+x[3]['why'] if x[3].get('why') else '') for x in nxt if x[2]=='pull.chain' and x[3]['result'] in('begin','skip','carry_to_boss','stand','regroup','gathered','wipe','stand_plan')]
                print(r,s,'%.0f'%t,'back',round(d['back_yd']),'near',d.get('nearest_spawn'),ch[:9],'deaths60',sum(x[2]=='death.died' for x in nxt))
