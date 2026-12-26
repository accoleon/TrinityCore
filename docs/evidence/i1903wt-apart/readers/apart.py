"""apart.py logs|SET...: members apart in the wind (Harsh Winds 1252825). For each wind and each member but the healer: stretches of over 3 s in the winds' reach more than 40 yd from the healer, or with
nobody else within 15 yd (alone). For each stretch: seconds, farthest, health at start and least, who closed the gap (yards each walked in the 4 s round its end), own answers."""
import sys,math,pickle,json,glob,sqlite3,bisect,collections as C,statistics as st
E=(0.45399,0.89101,-2978.3)
past=lambda p:p[0]*E[0]+p[1]*E[1]-E[2]
def at(v,ks,t,gap=5):
    i=bisect.bisect(ks,t);a=v[i-1] if i else None;b=v[i] if i<len(v) else None
    if a and t-a[0]>gap: a=None
    if b and b[0]-t>gap: b=None
    if a and b:
        f=(t-a[0])/max(1e-6,b[0]-a[0]);return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f,a[3]*100/max(1,a[4])
    a=a or b;return (a[1],a[2],a[3]*100/max(1,a[4])) if a else None
def logs():
    for p in sorted(glob.glob('logs/log-*.pkl')):
        S=pickle.load(open(p,'rb'));t=sorted(r[0] for r in S['taken'] if r[4]==1252825);
        if not t: continue
        best=max((sum((x-ph)%50<=11.7 for x in t),-ph) for ph in [y-k*.25 for y in t[:40] for k in range(0,45)]);ph=-best[1]
        W=[ph+50*k for k in range(-20,40)];W=[(w,w+11.2) for w in W if S['from']+15<=w<=S['to']-5]
        yield p[9:-4],S['members'],S['healer'],{g:S['pos'].get(g,[]) for g in S['members']},W,S['dead'],[(c[0],c[1],str(S['names'].get(c[2],c[2])),c[3]) for c in S['casts']],best[0]/len(t),{}
def keys(db):
    c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True)
    for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        h=next(g for g in M if M[g][2]=='healer');ev=[((t-s)/1000,g,ty,json.loads(p)) for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and feature='shelter' and t>=? order by t",(run,ins,s))]
        W=[]
        for t,g,ty,p in ev:
            if ty=='hold' and p.get('phase')=='wind' and (not W or t-W[-1][0]>15): W.append((t,t+p['ms_until_calm']/1000))
        P={g:[((t-s)/1000,x/100,y/100,hp,mh) for t,x,y,hp,mh in c.execute('select t,x,y,hp,max_hp from member_sample where run_id=? and guid=? and t>=? order by t',(run,g,s))] for g in M}
        D=[((t-s)/1000,g) for t,g in c.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t>=?",(run,ins,s)) if g in M]
        by=C.defaultdict(list)
        for x in ev: by[x[1]].append(x)
        yield db+'-'+M[h][0][-2:],M,h,P,W,D,[],1,by
def go(lab,it):
    n=0;nw=0;out=[];ms=0;far=0
    for l,M,h,P,W,D,casts,fit,by in it:
        n+=1;ks={g:[x[0] for x in P[g]] for g in M};dead=C.defaultdict(list)
        for t,g in D: dead[g].append(t)
        for a,b in W:
            seen=False;run={}
            T=[a+.25+.5*k for k in range(int((b-a)*2))]
            for t in T:
                q={g:at(P[g],ks[g],t) for g in M}
                q={g:p for g,p in q.items() if p and p[2]>0 and not any(d<=t<=d+60 and p[2]<=0 for d in dead[g])}
                if h not in q: continue
                for g,p in q.items():
                    if g==h or past(p)<0: continue
                    seen=True;ms+=.5;d=math.dist(p[:2],q[h][:2]);o=min((math.dist(p[:2],x[:2]) for k,x in q.items() if k!=g),default=99)
                    kind='far' if d>40 else 'alone' if o>15 else None;far+=(d>40)*.5
                    if kind: run.setdefault(g,[]).append((t,d,o,p[2],kind))
            nw+=seen
            for g,v in run.items():
                seg=[[v[0]]]
                for x in v[1:]:
                    if x[0]-seg[-1][-1][0]<=1: seg[-1].append(x)
                    else: seg.append([x])
                for s in seg:
                    dur=len(s)*.5
                    if dur<=3: continue
                    t0,t1=s[0][0],s[-1][0];mv=lambda k:sum(math.dist(x[:2],y[:2]) for x,y in zip([at(P[k],ks[k],t1-3+i*.5) or (0,0,0) for i in range(10)],[at(P[k],ks[k],t1-2.5+i*.5) or (0,0,0) for i in range(10)]) if x[:2]!=(0,0) and y[:2]!=(0,0))
                    fy=[x for x in s if x[4]=='far'];o=[(x[2],x[3].get('via'),x[3].get('index'),x[3].get('result')) for x in by.get(g,[]) if a-14<=x[0]<=t0+1 and x[2]=='target'][-3:];ho=[(x[3].get('via'),x[3].get('index')) for x in by.get(h,[]) if a-14<=x[0]<=t0+1 and x[2]=='target'][-1:]
                    ca=[f"{c[2]}@{c[0]-t0:.0f}" for c in casts if c[1]==g and t0-1<=c[0]<=t1+1][:7]
                    out.append((l,round(t0),round(t0-a,1),M[g][1],M[g][2][:4],dur,len(fy)*.5,round(max(x[1] for x in s)),round(max(x[2] for x in s)),round(s[0][3]),round(min(x[3] for x in s)),'to end '+str(round(b-t1,1)),'walk m/h',round(mv(g)),round(mv(h)),o,ho,ca))
    print('=====',lab,'fights',n,'winds',nw,'stretches over 3 s',len(out),'with over 3 s far',sum(x[6]>3 for x in out),'of them not the tank',sum(x[6]>3 and x[4]!='tank' for x in out),'member seconds',ms,'far share',round(far/max(ms,1),3))
    for x in out: print('  ',*x)
if __name__=="__main__":
  for a in sys.argv[1:]: go(a,logs() if a=='logs' else keys(a))
