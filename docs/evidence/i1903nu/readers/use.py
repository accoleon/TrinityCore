import pickle
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
ST=[9,49,89,129,169,210,250]
for x in P:
    nm={g:n[:4] for g,n,_ in x['pl']}
    print('==',x['suf'],x['id'])
    for t,g,f,ty,d,_,_ in x['ev']:
        r=(t-x['o'])/1000
        if r<-5 or t>x['e']: continue
        if f=='consumable' and ty=='used' and d['category']!='damage_potion': print(f"{r:6.1f} {nm[g]} {d['category']} {d['name']} hp {d['hp']:.0f}")
        if f=='death': 
            if ty in('died','revived'): print(f"{r:6.1f} {nm[g]} {ty} {d.get('how','')}")
        if f=='controller' and ty=='battle_res_hold': print(f"{r:6.1f} HOLD {d['target'][:4]} {d['reason']} next {d['next_charge_ms']} left {d['fight_left_s']:.0f} living {d['living']} charges {d['charges']} tank {d['tank_lives']}")
        if f=='controller' and ty=='order' and 'battle' in d.get('kind',''): print(f"{r:6.1f} BRES {d['bot'][:4]}->{d.get('target','')[:4]} {d['state']} {d['reason']}")
        if f=='recovery' and ty=='call': print(f"{r:6.1f} CALL {d['call']} charges {d['charges']} dead_ms {d['dead_ms']}")
