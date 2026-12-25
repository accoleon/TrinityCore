# when a stand's window would open if the share asked fell to S from LATE s after the stand on. usage: relax.py DB:RUN ...
import sys,sqlite3,json,statistics as st
rows=[]
for a in sys.argv[1:]:
    db,run=a.split(':'); d=sqlite3.connect(f"file:{db}?mode=ro",uri=True); W={}
    P={}
    for i,t,p in d.execute("select instance_id,t,payload from event_row where run_id=? and feature='pull' and type='stand_pack' order by t",(run,)):
        j=json.loads(p); P.setdefault(i,[]).append((t,j['near'],j['fighting']))
    for i,t,p in d.execute("select instance_id,t,payload from event_row where run_id=? and type='burst_window' order by t",(run,)):
        j=json.loads(p); k=(i,j['window'])
        if j['result']=='stood' and j.get('pack')!='gathered': W[k]=t
        elif j['result'] in('opened','not_gathered') and k in W: rows.append((W.pop(k),t,j['result'],P.get(i,[])))
print('windows that waited',len(rows),'now median',st.median((b-a)/1000 for a,b,_,_ in rows),'mean',round(st.mean((b-a)/1000 for a,b,_,_ in rows),1))
for late in(3,5):
    for S in(.8,.7,.6,.5):
        w=[];sh=[]
        for a,b,r,P in rows:
            x=next(((t,n/f) for t,n,f in P if a+late*1000<=t<b and f and n/f>=S),None)
            w.append(((x[0] if x else b)-a)/1000); 
            if x: sh.append(x[1])
        print(late,S,'median',round(st.median(w),1),'mean',round(st.mean(w),1),'earlier in',len(sh))
