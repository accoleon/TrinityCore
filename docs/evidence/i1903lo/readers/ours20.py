import pickle,json,collections as C,sys
F=[(f,p) for f,ps in(('kd3',('rb','rc','ra')),('kd4',('sa','sc')),('kd5',('ta','td'))) for p in ps]
only=sys.argv[1:] 
tot=C.defaultdict(lambda:[0,0]); byt=C.Counter()
for f,p in F:
    v=pickle.load(open(f+'.c.pkl','rb'))[p]; T=C.defaultdict(lambda:[0,0]); lines=[]
    for t,m,ft,ty,d,x,y in v['rows']:
        if m!='Tret' or not -8<=t<=21: continue
        if ft=='rotation' and ty=='cast_verified': lines.append((t-(d.get('read_ms') or 0)/1000,f"CAST {d['spell']} ->{d.get('target')} rage {d.get('power_before')} yd {d.get('cast_distance',0):.0f}"))
        elif ft=='rotation' and ty=='cast_unverified': lines.append((t,f"UNV {d['spell']} rage {d.get('power_before')} {d['why'][:40]}"))
        elif ft=='metrics' and ty=='aura' and d['what'] in('apply','remove','stack'): lines.append((t,f"   aura {d['what']} {d['spell']} x{d.get('stacks')}"))
        elif ft=='damage' and ty=='white': lines.append((t,f"      swing {d.get('outcome')} {d.get('original')}"))
        elif ft=='damage' and ty=='done' and 0<=t<=20:
            k=d.get('spell') or 1; T[k][0]+=d['amount']; T[k][1]+=1; byt[d.get('target')]+=d['amount']/7e6
            if k in(12294,50622,260798,1269383,1464,845,446005,7384,163201): lines.append((t,f"      dmg {k} ->{d['target']} {'CRIT ' if d['crit'] else ''}{d['amount']}"))
        elif ft in('cooldown','consumable') or (ft=='encounter' and ty in('walk','move_ability')) or (ft=='spacing' and ty=='out_of_melee') or ft=='target' and ty=='reach': lines.append((t,f"   {ft}/{ty} {json.dumps({k:d[k] for k in d if k in('spell','why','walk_s','walk_yd','used','category','name','victim','ms','in_reach','what','end')})}"))
    for k,x in T.items(): tot[k][0]+=x[0]/7; tot[k][1]+=x[1]/7
    if p in only:
        print('=====',p); [print(f"{t:7.2f} {s}") for t,s in sorted(lines)]
if not only:
    for k,x in sorted(tot.items(),key=lambda z:-z[1][0]): print(k,round(x[0]/1e6,3),'M',round(x[1],1))
    print(byt)
