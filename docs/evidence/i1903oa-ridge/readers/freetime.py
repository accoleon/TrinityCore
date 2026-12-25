# seconds from the tomb wave's landing to each freeing cast on a member, and what became of the waves without one; logs and ours
import pickle,sqlite3,json,collections as C,statistics as S
K=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb')); A=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903np-ridge/work/avatar.pkl','rb'))
FREE={1044:'Freedom',116841:"Tiger's Lust",642:'Divine Shield',58875:'Spirit Walk',227847:'Bladestorm',31224:'Cloak',45438:'Ice Block',1953:'Blink',212653:'Shimmer'}
for run,k in K.items():
    W=sorted(t for ev in A[run].values() for t,ty,s in ev if s==1241463 and ty=='cast')
    c=[x for x in k['casts'] if x[3]=='cast' and x[2] in FREE and x[1] in k['pl']]
    out=[]
    for w in W: out.append((round(w),[(round(x[0]-w,1),FREE[x[2]],k['pl'][x[1]][0].split('-')[0],'->',(k['pl'].get(x[8]) or ('self',))[0].split('-')[-1]) for x in c if -0.5<=x[0]-w<=12]))
    print('LOG',run,'waves',len(W)); [print('   ',o) for o in out]
d=sqlite3.connect('file:../nv.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for route,inst,st in d.execute('select route,instance_id,started_ms from keystone_run where run_id=? order by 1,2',(run,)).fetchall():
    b=sorted(t for t, in d.execute('select c.begin_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591',(run,inst))); W=[]
    for t in b:
        if not W or t-W[-1]>6000: W.append(t)
    f=[(t,json.loads(p)['spell']) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='rotation' and type like 'cast_%verified'",(run,inst)) if json.loads(p)['spell'] in FREE]
    r=[]
    for w in W: r.append((round((w-st)/1000),[(round((t-w)/1000,1),FREE[s]) for t,s in sorted(f) if -500<=t-w<=12000]))
    print('OURS',route,inst,'waves',len(W),'with Freedom/Lust',sum(any(x[1] in('Freedom',"Tiger's Lust") for x in o[1]) for o in r),[x for o in r for x in o[1] if x[1] in('Freedom',"Tiger's Lust",'Divine Shield','Bladestorm')])
