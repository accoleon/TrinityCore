import sqlite3,sys,json,collections as C,statistics as S
from dl import fights
SP={62:'Arcane',65:'HPal',71:'Arms',257:'HPri',261:'Subtl',262:'Elem',264:'RSham',266:'Demo',268:'Brew',104:'Guard',250:'Blood',263:'Enh'}
tot=C.defaultdict(lambda:[0,0.,[],[]])
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
    for eid,run,inst,a,e,res,ks in list(fights(d,3208)):
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ks[0],)))
        A=C.defaultdict(list); 
        for t,g,w,du in d.execute('select t,guid,what,duration_ms from member_aura where run_id=? and instance_id=? and spell=1235549 and t between ? and ? order by t,id',(run,inst,a,e+3000)): A[g].append((t,w,du))
        D=C.defaultdict(list)
        for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1235549 and t between ? and ?',(run,inst,a,e)): D[g].append(t)
        n=sum(map(len,D.values())); m=(e-a)/60000
        ap=[]
        # applications from ticks: a gap of more than 3 s starts a new one
        for g,v in D.items():
            cur=[v[0]]
            for t in v[1:]:
                if t-cur[-1]>3000: ap.append((cur[0],g,len(cur))); cur=[t]
                else: cur.append(t)
            ap.append((cur[0],g,len(cur)))
        dis=[(round((t-a)/1000,1),SP.get(M.get(g)),json.loads(p).get('spell')) for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='dispel' and type='cast' and t between ? and ?",(run,inst,a,e))]
        k=(ks[2],ks[1]); tot[k][0]+=n; tot[k][1]+=m; tot[k][2]+=[x[2] for x in ap]
        if '-v' in sys.argv:
            print('##',db,'i%d'%inst,ks[2],ks[1],res,'%.0f s ticks/min %.1f'%((e-a)/1000,n/m)); print('   dispels',dis)
            for x in sorted(ap): print('    %.1f %s ticks %d'%((x[0]-a)/1000,SP.get(M.get(x[1]),x[1]),x[2]),[(round((t-x[0])/1000,1),w,du) for t,w,du in A[x[1]] if -500<=t-x[0]<=18000])
for k,v in sorted(tot.items()): print(k,'ticks/min %.1f'%(v[0]/v[1]),'applications/cycle',round(len(v[2])/(v[1]*60/63.1),2),'ticks per application',C.Counter(v[2]),'mean %.1f'%S.mean(v[2]))
