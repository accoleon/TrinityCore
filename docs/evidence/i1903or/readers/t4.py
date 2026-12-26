import pickle,bisect,sqlite3,json
K=pickle.load(open('or.pkl','rb'))
d=sqlite3.connect('file:or.sqlite?mode=ro',uri=True); un=dict(d.execute('select id,name from unit'))
for k in K:
    if k['route']!='log-24460440' or not k['dead']: continue
    print('=== inst',k['inst'],'dead',round(k['dead'],1)); T=k['dead']; tk=k['tk']; ev=[]
    M=k['M']
    for t,hr,ab,sp,s,o,mh,kd in d.execute("select t,health_removed,absorbed,spell,source,hp,max_hp,killed from damage_taken where guid=? and t between ? and ? and run_id=(select max(run_id) from keystone_run)",(tk,k['st']+(T-7)*1000,k['st']+T*1000+50)): ev.append((t,f"   dmg {round(100*(hr or 0)/mh)}% {sp or 'melee'} {un.get(s)} -> {round(100*o/mh)}{' DEAD' if kd else ''}",round(100*(hr or 0)/mh)))
    for t,g,sp,ta,e,o in d.execute("select t,guid,spell,target,effective,target_max_hp from heal_done where run_id=(select max(run_id) from keystone_run) and t between ? and ? and guid in(%s)"%','.join(map(str,M)),(k['st']+(T-7)*1000,k['st']+T*1000+50)):
        if un.get(ta)==M[tk][1] and e and 100*e/o>=3: ev.append((t,f"   heal +{round(100*e/o)}% {sp} by {M[g][0]}",9))
    for x in k['rows']:
        if T-8<x['t']<T: ev.append((x['ms'],f"CAST {x['s']} {x['how']} on {x['tg']} thp {round(x['thp'] or -1)} tank {round(x['tank'])} low {round(x['low'])} {x['loww']} P{x['p']} lands {x['j'].get('land_in_ms','')} short {round((x['j'].get('short') or 0)/1000)}k",9))
    for t,s,_ in [e for e in sorted(ev,key=lambda x:x[0]) if e[2]>=5]: print(round((t-k['st'])/1000-T,2),s)
