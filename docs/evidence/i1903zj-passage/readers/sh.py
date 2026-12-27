import sqlite3,json,sys,math
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); want=sys.argv[2].split(',')
M={g:(n[-2:],s,k) for k,g,n,s in c.execute('select keystone_run,guid,name,spec from keystone_member')}
S={65:'Pal',71:'Arms',250:'Blood',261:'Sub',262:'Ele'}
W=[(4718,-4879,-26.2),(4728,-4873.5,-26.6),(4734,-4869.5,-26.9),(4742,-4868.2,-27.6),(4755,-4870.5,-28.1),(4765,-4871,-30.4),(4770,-4871,-32.3),(4775,-4870,-37.1),(4780,-4868,-42),(4798,-4868.5,-55.9),(4800,-4864.3,-55.9),(4811.5,-4855.5,-55.7),(4818.8,-4860.9,-55.4),(4833.5,-4857.5,-54.3)]
C=[0]
for a,b in zip(W,W[1:]): C.append(C[-1]+math.dist(a,b))
def prog(x,y):
    best=(9e9,0)
    for i,(a,b) in enumerate(zip(W,W[1:])):
        dx,dy=b[0]-a[0],b[1]-a[1]; t=max(0,min(1,((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy)))
        d=math.hypot(x-a[0]-t*dx,y-a[1]-t*dy)
        if d<best[0]: best=(d,C[i]+t*(C[i+1]-C[i]))
    return best[1]
for t,g,p in c.execute("select t,guid,payload from event_row where feature='passage' and type='cast' and json_extract(payload,'$.spell')=114018 order by t").fetchall():
    k=M[g][2]
    if M[g][0] not in want: continue
    gs=[(x,m[1]) for x,m in M.items() if m[2]==k]; q=','.join(str(x) for x,_ in gs)
    print('==',M[g][0])
    for x,s in gs:
        P=c.execute('select t,x/100.0,y/100.0 from member_sample where guid=? and t between ? and ? order by t',(x,t-600,t+15800)).fetchall()
        o=[];last=-9
        for a,b,d in P:
            r=(a-t)/1000
            if r-last>=.95: o.append(f'{r:.1f}:{prog(b,d):.0f}'); last=r
        print('  %-5s'%S[s],' '.join(o))
    for e in c.execute(f"select t,guid,payload from event_row where feature='encounter' and type='move_ability' and guid in ({q}) and t between ? and ? order by t",(t-9000,t+15800)):
        d=json.loads(e[2]); print('   ability %.1f'%((e[0]-t)/1000),S[M[e[1]][1]],d['name'],d.get('why'),d.get('result'))
    for e in c.execute("select b.begin_ms,u.name,u.entry,b.begin_x,b.begin_y from creature_combat b join unit u on u.id=b.unit where b.instance_id=(select instance_id from keystone_run where id=?) and b.begin_ms between ? and ? order by 1",(k,t-500,t+16500)): print('   fight %.1f'%((e[0]-t)/1000),*e[1:])
