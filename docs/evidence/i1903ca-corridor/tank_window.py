import sqlite3,json,math,sys,bisect
db,run=sys.argv[1],int(sys.argv[2]); LIM=int(sys.argv[3]) if len(sys.argv)>3 else 420
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
corr=[]
for r in "26968381 26976463 26582959 27177711 27217303 27263458".split():
    p=json.load(open(f"/home/accoleon/.claude-personal/jobs/25936b7b/tmp/corr-{r}.json")); corr+=[(a[1],a[2],b[1],b[2]) for a,b in zip(p,p[1:]) if b[0]-a[0]<6 or math.hypot(b[1]-a[1],b[2]-a[2])<60]
grid={}
def off(x,y):
    k=(round(x),round(y))
    if k in grid: return grid[k]
    m=1e9
    for ax,ay,bx,by in corr:
        if min(ax,bx)-x>m or x-max(ax,bx)>m or min(ay,by)-y>m or y-max(ay,by)>m: continue
        L=(bx-ax)**2+(by-ay)**2; f=max(0,min(1,((x-ax)*(bx-ax)+(y-ay)*(by-ay))/L)) if L else 0
        m=min(m,math.hypot(x-ax-f*(bx-ax),y-ay-f*(by-ay)))
    grid[k]=m; return m
tot=[0,0]
q=lambda s,*a:c.execute(s,a).fetchall()
sc=None
for kid,inst,t0,party in q("select id,instance_id,started_ms,party from keystone_run where run_id=? order by id",run):
    mem=q("select guid,name,role from keystone_member where keystone_run=?",kid)
    tank=[m for m in mem if m[2].lower().startswith('tank')][0]
    pts=q("select t,x,y,hp from member_sample where run_id=? and guid=? and instance_id=? and t between ? and ? order by t",run,tank[0],inst,t0,t0+LIM*1000)
    sc=100
    last=None;n=o=0;cl={}
    for t,x,y,hp in pts:
        x/=sc;y/=sc
        if last is None or math.hypot(x-last[0],y-last[1])>=3:
            n+=1; last=(x,y)
            if off(x,y)>10: o+=1; k=(round(x/25)*25,round(y/25)*25); cl[k]=cl.get(k,0)+1
    tot[0]+=n;tot[1]+=o
    cc=q("select u.entry,u.name,(k.begin_ms-?)/1000.0,k.begin_x,k.begin_y,k.boss from creature_combat k join unit u on u.id=k.unit where k.run_id=? and k.instance_id=? and k.begin_ms between ? and ? order by k.begin_ms",t0,run,inst,t0,t0+LIM*1000)
    st=[(round(z[2]),z[0]) for z in cc if math.hypot(z[3]-4216.7,z[4]+5144)<9 and z[0]==241816]
    g2=[z[2] for z in cc if math.hypot(z[3]-4163,z[4]+5156)<14 or math.hypot(z[3]-4123,z[4]+5124)<8]
    hb=[z[2] for z in cc if 'Hoardmonger' in z[1]]
    deaths=0
    for m in mem:
        al=True
        for (hp,) in q("select hp from member_sample where run_id=? and guid=? and instance_id=? and t between ? and ? order by t",run,m[0],inst,t0,t0+LIM*1000):
            if hp==0 and al: deaths+=1
            al=hp>0
    print(tank[1],"strikers",st,"steps",n,"off",f"{100*o/max(1,n):.1f}%","gather2",round(min(g2)) if g2 else None,"hoard",round(hb[0]) if hb else None,"deaths",deaths,"cl",sorted(cl.items(),key=lambda a:-a[1])[:4])
print("total",tot,f"{100*tot[1]/tot[0]:.1f}%")
