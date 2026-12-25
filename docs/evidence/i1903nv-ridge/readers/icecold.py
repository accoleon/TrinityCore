# Ice Cold 414658: the logged mages' casts and yards walked in its 6 s. usage: icecold.py ; ours: icecold.py DB RUN
import pickle,sys,sqlite3,statistics as S
if len(sys.argv)<3:
    K=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nt-ridge/work/casts.pkl','rb')); n=[];y=[]
    for run,k in K.items():
        for c in k['casts']:
            if c[2]!=414658 or c[3]!='cast': continue
            w=[q for q in k['casts'] if q[1]==c[1] and c[0]+.05<q[0]<c[0]+6 and q[2]>1 and q[3]=='cast']; p=[(q[0],q[4]/100,q[5]/100) for q in w if q[4] is not None]
            v=[((a[1]-b[1])**2+(a[2]-b[2])**2)**.5/(b[0]-a[0]) for a,b in zip(p,p[1:]) if b[0]-a[0]>.3]
            n.append(len(w)); y.append(max(v or [0])); print(run,round(c[0]),'casts in it',len(w),[k['ab'].get(q[2]) for q in w][:8],'fastest yd/s %.1f'%y[-1])
    print('uses',len(n),'casts median',S.median(n),'fastest yd/s median %.1f'%S.median(y),'most %.1f'%max(y))
else:
    d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); v=[]; n=[]
    for t,g in d.execute("select t,guid from member_aura where run_id=? and spell=414658 and what=0",(run,)).fetchall():
        p=d.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? and hp>0 order by t",(run,g,t+300,t+5800)).fetchall()
        v.append(max([((a[1]-b[1])**2+(a[2]-b[2])**2)**.5/100/((b[0]-a[0])/1000) for a,b in zip(p,p[1:]) if b[0]>a[0]] or [0]))
        n.append(d.execute("select count(distinct t/500) from damage_done where run_id=? and guid=? and t between ? and ?",(run,g,t+1500,t+5800)).fetchone()[0])
    print('uses',len(v),'fastest yd/s median %.1f'%S.median(v),'most %.1f'%max(v))
