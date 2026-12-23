import pickle,json,collections as C
P=[x for x in pickle.load(open('hoard.pkl','rb')) if x['suf'][0]=='b']
for x in P[:4]+P[5:6]:
    print('==',x['suf'],x['id']); last=None
    for t,g,f,ty,d,_,_ in x['ev']:
        r=(t-x['o'])/1000
        if t>x['e']: break
        if f=='controller' and ty=='cooldown_plan':
            s=json.dumps(d)
            print(f"{r:7.1f} PLAN {s[:900]}")
        if f=='controller' and ty=='order' and d.get('kind')=='group_cooldown' and d['state'] in('issued','fired','cancelled','refused','expired') and r>-20: print(f"{r:7.1f} {d['bot'][:4]} {d['spell_name']} {d['state']} {d['reason']} win {d.get('driver_spell')} starts {d.get('window_start_in_ms')} driver {d.get('driver')}")
