import pickle,math,sys
r=pickle.load(open(sys.argv[1],'rb')); SP=int(sys.argv[2]); LIM=int(sys.argv[3]) if len(sys.argv)>3 else 99
v=[x for x in r if x['spell']==SP and x['end']=='completed']
for x in v[:LIM]:
    print(f"\n## {x['set']} {x['inst']} {x['route']} t={x['t']} g{x['guid']} near {x['nearest'] and round(x['nearest'])} home {x['home'] and round(x['home'])} motion {x['motion']} share {x['share']} kill {x['kill']} after {x['after']}")
    print('  mem',[(m['spec'],round(math.hypot(m['x']-x['x'],m['y']-x['y'])),f"{100*m['hp']//m['mh']}%") for m in x['mem'].values()])
    print('  kicks',[(k[0],k[1],k[2],'self' if k[3]==x['guid'] else k[3],k[4][:9]) for k in x['kicks'] if k[0]>-15])
    last=None
    for t,s,ty,j in x['ev']:
        if ty=='interrupt_outcome': continue
        if ty=='order' and j.get('kind')!='kick': continue
        if ty=='order':
            if j.get('state') in('accepted',): continue
            o=f"{t} {s} order {j['spell']} {j['state']} {j['reason']} att{j['attempt']} step{int(j.get('step_in',0))} cost{j['cost']:.2f} due{j['due_in_ms']} own{int(j['cast_id']==x['cast'])}"
        else: o=f"{t} {s} {ty} "+str({a:b for a,b in j.items() if a in('why','spell','bot','casts','left_ms','walk_yd','distance','end_in_ms','covers','reason')})
        print('   ',o[:330])
