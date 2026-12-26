from hunger import *
for K in keys(sys.argv[1]):
    if K['label'].split()[1] not in sys.argv[2:]: continue
    e=[e for e in extra(K)[0] if e[0]>90 and (e[2] or 0)-e[0]>2][0];print('==',K['label'],round(e[0],1),round(e[2]-e[0],1))
    for t,g,f,ty,d in K['ev']:
        if e[0]-.5<=t<=e[2]+1 and ((f=='pull' and ty in('stand','chain') and d.get('result')!='member_wait') or (f=='controller' and ty=='stand_focus') or (f=='target' and ty=='assist' and d.get('entry')==245567)):
            print('  ',round(t-e[0],1),SP.get(K['members'].get(g,(0,0))[1],''),ty,' '.join(f'{k}={v if not isinstance(v,float) else round(v,1)}' for k,v in d.items() if k not in('group','instance_id','chain','tank_hp_pct','party'))[:230])
