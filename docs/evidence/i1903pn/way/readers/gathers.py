"""The way after a boss, log beside keys: every group of route pulls that joins the fight, what is still alive with its health, and each fight's damage.
gathers.py DB[:RUN] ROUTE [PARTY_INSTANCE,...]"""
import sys,re,json,pickle,sqlite3,collections as C
W='/home/accoleon/wowmidnight/'
sys.path[:0]=['/home/accoleon/wowmidnight-runtime/evidence/i1903oc/work']
from parts import ours
SKIP={246591}; DROP={'Glacial Tomb','Snake','Timid Treehopper'}
def show(name,us,dead,a,z,dmg):
    print('##',name,f'{a:.0f} to {z:.0f}, deaths at',[round(x-a) for x in dead if a<=x<=z])
    U=sorted((u for u in us if a<=u[0]<=z),key=lambda u:u[0]); g=[]
    for u in U:
        if g and u[0]-g[-1][0]<=4: g[-1][1].append(u); g[-1][0]=u[0]
        else: g.append([u[0],[u],u[0]])
    for i,(_,x,t) in enumerate(g):
        live=[u for u in U if u[0]<t-.01 and u[1]>t+.3 and u not in x]
        h=sorted((u[4](t) for u in live),reverse=True); n=C.Counter(u[5] or u[3][:14] for u in x)
        nx=g[i+1][2] if i+1<len(g) else z
        d=sum(v for q,v in dmg if t<=q<nx)/max(1,nx-t)/1e6
        print(f"  +{t-a:4.0f} joins {len(x):2d} "+' '.join(f'{k}x{v}' for k,v in n.items())+f" | alive {len(live)} health {sum(h)/100:.1f} [{' '.join('%d'%p for p in h)}] | {len(live)+len(x)} | last of them dead +{max(u[1] for u in x)-a:.0f} | {d:.2f}M/s till next")
pulls={}
for m in re.finditer(r'^route keystone/(\S+) (\d+) spawn (\S+)',open(W+'dungeon_guides/den-of-nalorakk.guide').read(),re.M):
    if m[1]==sys.argv[2]:
        for s in m[3].split(','): pulls[int(s)]='#'+m[2]
def logside():
    refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
    r=refs[int(sys.argv[2].split('-')[1])]; us=[];dm=[]
    for k,u in r['U'].items():
        if not u['ev'] or u['name'] in DROP or u['entry'] in SKIP: continue
        ev=u['ev']; f=min([ev[0][0]]+[h[0] for h in u['hit'][:1]])
        def hp(t,ev=ev):
            p=[e for e in ev if e[0]<=t and e[2] is not None and e[3]]; return 100*p[-1][2]/p[-1][3] if p else 100
        us.append((f,ev[-1][0],u['entry'],u['name'],hp,None)); dm+=[(e[0],e[1] or 0) for e in ev]
    b=r['bosses']; show('LOG',us,[d[0] for d in r['deaths']],b[0][2],b[1][1],dm); show('LOG start',us,[d[0] for d in r['deaths']],0,b[0][1],dm)
if __name__=='__main__':
    p,_,run=sys.argv[1].partition(':'); d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); run=int(run or d.execute('select max(run_id) from keystone_run').fetchone()[0])
    logside(); want=set(map(int,sys.argv[3].split(','))) if len(sys.argv)>3 else None
    for inst,st in d.execute('select instance_id,started_ms from keystone_run where run_id=? and route=? order by instance_id',(run,sys.argv[2])).fetchall():
        if want and inst not in want: continue
        f=lambda t:(t-st)/1000
        eng={}
        for t,q in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' order by t",(run,inst)):
            j=json.loads(q); eng[j['guid']]=j['spawn_id']
        us=[]
        for u,g,en,nm,s,e in d.execute("select c.unit,u.guid,u.entry,u.name,min(c.begin_ms),max(coalesce(c.end_ms,c.begin_ms)) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid like 'Creature%' group by 1",(run,inst)):
            if en in SKIP or nm in DROP: continue
            def hp(t,u=u):
                q=d.execute("select hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1",(run,inst,u,st+t*1000)).fetchone()
                return 100*q[0]/max(1,q[1]) if q else 100
            sp=eng.get(g); us.append((f(s),f(e),en,nm,hp,pulls.get(int(sp)) if sp else None))
        dm=[(f(t),v or 0) for t,v in d.execute("select t,amount+coalesce(absorbed,0) from damage_done where run_id=? and instance_id=?",(run,inst))]
        b=[d.execute("select min(begin_ms),max(end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=?",(run,inst,e)).fetchone() for e in (241812,244100)]
        end=max(x[0] for x in dm); a=f(b[0][1]) if b[0][1] else 0; z=f(b[1][0]) if b[1][0] else end
        dead=[f(t) for t, in d.execute("select t from damage_taken where run_id=? and instance_id=? and killed=1",(run,inst))]
        show(f'key {inst}',us,dead,a,z,dm)
        if b[0][0]: show(f'key {inst} start',us,dead,0,f(b[0][0]),dm)
