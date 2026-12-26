# every press of a group cooldown in minutes around the bosses: ours (second relative to boss start) for Aura Mastery and Rallying Cry
import pickle,sqlite3,json,collections as C
for n in('uq','ul'):
    P={k['name']:r for k,r in pickle.load(open(n+'.pkl','rb'))}
    c=sqlite3.connect(n+'.sqlite'); s0=dict(c.execute('select instance_id,started_ms from keystone_run'))
    b=C.defaultdict(list)
    for i,a,e,x in c.execute('select c.instance_id,begin_ms,u.name,1 from creature_combat c join unit u on u.id=c.unit where boss=1 order by begin_ms'):
        if i in s0 and (not b[i] or b[i][-1][1]!=e): b[i].append(((a-s0[i])/1000,e))
    for nm in('Aura Mastery','Rallying Cry','Anti-Magic Zone'):
        o=[]
        for i,v in sorted(b.items()):
            pr=[r['t'] for r in P.get(f'{n}-{i}',[]) if r['n']==nm]
            for t,e in v:
                last=[p for p in pr if p<=t+15]; o.append((e,round(max(last)-t) if last else None))
        d=C.defaultdict(list); [d[e].append(x) for e,x in o]
        print(n,nm,'last press relative to the pull (s):',{e:sorted(x for x in v if x is not None) for e,v in d.items()})
