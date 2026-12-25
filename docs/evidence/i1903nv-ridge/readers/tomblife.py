# Glacial Tombs: creatures struck, life (first to last damage; ours first sample to last blow), health, how many stand at once; ours beside the logs. usage: tomblife.py DB RUN
import sys,sqlite3,pickle,statistics as S
R=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(p*len(v)))]
def show(n,T,keys):
    # T: (start,end,key,maxhp,strikes)
    life=[b-a for a,b,*_ in T]; at=[sum(1 for y in T if y[2]==x[2] and abs(y[0]-x[0])<1.5) for x in T]
    print(n,'tombs a key',round(len(T)/keys,1),'life median %.1f p75 %.1f p90 %.1f over 7 s %.0f%%'%(S.median(life),q(life,.75),q(life,.9),100*sum(l>7 for l in life)/len(life)),'max hp',S.median(x[3] for x in T),'together',round(S.mean(at),1))
# from the prison's first tick on its member to its death
L=[]
for r in R:
    for k,u in r['U'].items():
        if u['entry']==246591 and u['ev']: L.append((u['ev'][0][0],u['ev'][-1][0],r['run'],u['ev'][0][3],len(u['ev'])))
show('logs',L,len(R)); 
for lv in(20,):
    x=[t for t in L if t[2] in(24953478,23351536,24460440,23320902,26968381)]; show('own logs',x,5)
for a in sys.argv[1:]:
    db,run=a.split(':'); d=sqlite3.connect(f"file:{db}?mode=ro",uri=True); T=[]
    for i,g,a,b,h in d.execute("select d.instance_id,d.target,min(d.t),max(d.t),0 from damage_done d join unit u on u.id=d.target where d.run_id=? and u.entry=246591 group by d.instance_id,d.target",(run,)): T.append((a/1000,b/1000,i,(d.execute('select max(max_hp) from creature_sample where unit=?',(g,)).fetchone()[0] or 0),0))
    show(a,T,d.execute("select count(*) from keystone_run where run_id=?",(int(run),)).fetchone()[0])
