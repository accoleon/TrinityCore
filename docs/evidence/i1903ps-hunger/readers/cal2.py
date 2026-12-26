exec(open('/tmp/cal.py').read().split("rows=[];r=None")[0])
import itertools
D=[]
for db in('oj','on','os','ov','ox','oy','pd','pg'):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    for k,rn,i,st,route in d.execute('select id,run_id,instance_id,started_ms,route from keystone_run where run_id=(select max(run_id) from keystone_run)').fetchall():
        tk=d.execute('select guid from keystone_member where keystone_run=? and spec in(104,250,268)',(k,)).fetchone()
        if not tk: continue
        tank=tk[0]
        for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='walk_plan' and payload like '%planned%' and t<? order by t",(rn,i,st+300000)).fetchall():
            T=(t-st)/1000; j=json.loads(p)
            if not j.get('gather'): continue
            legs=[(int(x.split('+')[0]),'+' in x) for x in j['order'].split(',') if x]
            tp=d.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,tank,t)).fetchone()
            if not tp or not legs: continue
            pats=[];jn=False;hs=[h for h,_ in legs]
            for s,N,lv in((11000504,P504,10.5),(11000565,P565,98.7)):
                if s in hs or d.execute("select 1 from event_row where run_id=? and instance_id=? and feature='pull' and type in('engaged','kill') and payload like ? and t<? limit 1",(rn,i,f'%"spawn_id":{s},%',t)).fetchone(): continue
                pats.append((N,lv)); jn|=bool(d.execute("select min(t) from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and payload like ? and t between ? and ?",(rn,i,f'%"spawn_id":{s},%',t,t+70000)).fetchone()[0])
            if pats: D.append((route[-8:],db,k,T,j['pull_n'],tp,legs,pats,jn))
def course(tp,legs,dy):
    W=[tp];lead=0
    for n,(h,many) in enumerate(legs):
        if h not in SP: continue
        x,y=SP[h][:2]; a=W[-1]; f=math.dist(a,(x,y)); r=dy if not many else min(dy,8)
        if f>r: W.append((a[0]+(x-a[0])*(f-r)/f,a[1]+(y-a[1])*(f-r)/f))
        if not n: lead=len(W)-1
    fh=next((SP[h][:2] for h,_ in reversed(legs) if h in SP and SP[h][2]!=2),W[-1]); W.append(fh)
    return W,lead
if __name__=='__main__':
    print(len(D),'joins',sum(x[8] for x in D))
    for dy in(0,20,30,40):
        for paces in((8,6,4),(8,7,6),(9,8,7)):
            for walk in(13,16.5):
                J=[];O=[]
                for r,db,k,T,n,tp,legs,pats,jn in D:
                    W,lead=course(tp,legs,dy); c=chance(W,lead,T,pats,0,paces,walk); (J if jn else O).append((round(c,2),r,n))
                f=lambda q:(sum(x[0]>.9 for x in q),sum(.6<x[0]<.9 for x in q),sum(.2<x[0]<.5 for x in q),sum(x[0]==0 for x in q))
                print(dy,paces,walk,'joined 1/.67/.33/0',f(J),'not',f(O),'n1 not',f([x for x in O if x[2]==1]))
