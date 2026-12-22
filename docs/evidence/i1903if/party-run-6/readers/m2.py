from common import *
import re
res=C.defaultdict(list)
for P in parties():
    s,M=P['s'],P['M']; q=P['q']; t0=P['t0']
    E=[(t,g,k,J(p),x,y) for t,g,k,p,x,y in P['ev']]
    tank=[g for g,v in M.items() if v=='Brew'][0]
    boss1=P['enc'][0][1] if P['enc'] else 1e9
    cap=[(t,d) for t,g,k,d,x,y in E if k=='pull.capacity']
    dec=[(t,d) for t,d in cap if d['result']=='decide']; out=[(t,d) for t,d in cap if d['result']=='outcome']
    deaths=[(t,g) for t,g,k,d,x,y in E if k=='death.died']
    first=None
    for t,d in dec:
        o=next(((a,b) for a,b in out if a>t and b.get('seq')==d.get('seq') and b.get('chain')==d.get('chain')),None)
        n=d['chosen']+d.get('beside',0)
        if first is None:
            first=1; res['first_decide'].append((s,d['chosen'],d.get('beside'),d.get('proj_summoned'),str(d.get('patrols','')),d.get('gather_max')))
            if o and o[1].get('proj_damage') and 'damage' in o[1]: res['first_dmg_over_proj'].append((s,round(o[1]['damage']/o[1]['proj_damage'],2)))
            l=next((b for a,b in cap if b['result']=='learn' and a>t),None)
            if l: res['first_mult'].append((s,round(l['damage_mult'],2),round(l['aoe_exp'],2)))
        if d.get('patrols'): res['patrol_dec'].append((s,round(t),d['chosen'],str(d['patrols'])[:30],d.get('proj_kill_s')))
        if d.get('proj_summoned') : res['summ'].append((s,d['proj_summoned']))
        if 'patrols' in d and 0: pass
        bound=d.get('gather_max') or 0
        if bound and d['chosen']+d.get('beside',0)>bound: res['over_bound'].append((s,round(t),d['chosen'],d.get('beside'),bound))
        if o and n>=12: res['big12'].append((s,n,sum(t<=dt_<=o[0] for dt_,g in deaths)))
    res['all_mult'].extend([(s,round(b['damage_mult'],2),round(b['aoe_exp'],2)) for a,b in cap if b['result']=='learn'][-1:])
    res['outcome_ratio'].append((s,[round(b['damage']/b['proj_damage'],2) for a,b in out if b.get('proj_damage') and 'damage' in b][:8]))
    # run back deaths: within 30 s of a recovery.resume with wipe
    for t,g,k,d,x,y in E:
        if k=='recovery.resume' and d.get('wipe'):
            v=[(round(a-t),M[h]) for a,h in deaths if t<a<=t+40]
            if v: res['after_resume'].append((s,round(t),v))
    # escort orders open at death
    es={}
    for t,g,k,d,x,y in E:
        if k=='controller.order' and d.get('role')=='escort':
            es.setdefault((g,d['order_id']),[t,None])
            if d['state'] not in('issued','accepted','fired'): es[(g,d['order_id'])][1]=t
    dd=[(round(a),M[g]) for a,g in deaths for (h,i),(b,e) in es.items() if h==g and b<=a<=(e or b+20)+3]
    if dd: res['escort_deaths'].append((s,len(set(dd)),len(es)))
    res['escort_n'].append((s,len(es),sum(1 for v in es.values() if v[1])))
    # boss fights: bellows cooldowns, cone stand healer
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    for i,e in enumerate(H):
        bel=[]
        for t,g,k,d,x,y in E:
            if k=='damage.taken' and d['spell'] in(1234681,1235125) and e[1]<=t<=e[2]:
                if not bel or t-bel[-1][0]>12: bel.append((t,d['spell']))
        cds=[(t,d.get('spell')) for t,g,k,d,x,y in E if k in('rotation.cast_verified','rotation.cast_unverified') and e[1]-5<=t<=e[2] and d.get('spell') in(98008,108280,97462)]
        dfs=[(t,g) for t,g,k,d,x,y in E if k=='controller.order' and d.get('kind')=='defensive' and d.get('state')=='fired' and e[1]-5<=t<=e[2]]
        N={98008:'SL',108280:'HT',97462:'RC'}
        line=[]
        for j,(t,sp) in enumerate(bel):
            r=[N[c_] for a,c_ in cds if t-8<=a<=t+4]
            own=len({g for a,g in dfs if t-8<=a<=t+4})
            line.append(f"{j+1}{'H' if sp==1235125 else 'R'}:{'+'.join(r) or '-'}/{own}")
        res['bellows'].append((s,i+1,' '.join(line)))
    # Spirit / Tender
    finished=[];
    for t,g,k,d,x,y in E:
        if k=='damage.taken' and d['spell']==1241214: finished.append(t)
    res['bolt_hits'].append((s,len(finished)))
for k,v in res.items():
    print('##',k)
    for x in v: print(' ',x)
