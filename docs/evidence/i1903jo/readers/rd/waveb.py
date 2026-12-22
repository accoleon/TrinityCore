"""waveb.py DB SFX,..: ordinary map: per party the living pull numbers, deaths, wipes, route pull rows."""
import sqlite3,json,sys,collections
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
run=c.execute('select run_id from run order by run_id desc limit 1').fetchone()[0]
for s in sys.argv[2].split(','):
    B={g:n for g,n in c.execute("select guid,name from bot where name like ?",('%'+s,))}
    if not B: print(s,'no bots'); continue
    q=','.join(map(str,B))
    T0=None; out=[]; dead=[]; ty=collections.Counter()
    for t,f,k,p,g in c.execute(f"select t,feature,type,payload,guid from event where run_id=? and guid in ({q}) and (subsystem='pull' or (feature='death' and type='died') or feature='run' or type='wipe') order by t",(run,)):
        d=json.loads(p); ty[f+'.'+k]+=1
        if k=='died': dead.append((t,B[g][:-2])); continue
        r=d.get('route_pull') or d.get('route_pulls')
        if d.get('result') in('collapse_begin','commit','stand') or k in('committed','commit','wipe','ended'):
            T0=T0 or t; out.append((round((t-T0)/1000),k,d.get('result'),d.get('pull_n'),r,d.get('fighting')))
    print(s,'deaths',[(round((t-T0)/1000),m) for t,m in dead] if T0 else dead); print('   ',out[:14]); print('   ',[k for k,_ in ty.most_common(14)])
