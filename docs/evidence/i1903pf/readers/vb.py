# Vampiric Blood against the windows in which the Matriarchs on the tank carry four stacks or more: as cast, and kept for a window that begins within 25 s
import sqlite3,json,pickle,collections as C
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1',uri=True)
D=pickle.load(open('/tmp/nx/no.pkl','rb')); O=pickle.load(open('/tmp/nx/dk.pkl','rb')); DUR=14; tot=[0,0,0]; res={}
for k,v in D.items():
    if k.startswith('log'): continue
    g=v['guid']; f=lambda t:(t-v['start'])/1000; vb=[]; dead=[]; ms={}; ys={}; shiv=[]; md={}
    for m in range(g,g+5):
        for t,fe,ty,p in c.execute("select t,feature,type,payload from event indexed by event_guid_t where guid=? and t between ? and ? and run_id=3 and subsystem='Combat'",(m,v['start'],v['last'])):
            if ty=='cast_verified':
                s=json.loads(p)
                if s.get('spell')==55233 and m==g: vb.append(f(t))
                if s.get('spell')==5938: shiv.append((f(t),s.get('target_entry')))
            elif ty=='done' and '"killed":true' in p and '24180' in p:
                d=json.loads(p); (ys if d['target_entry']==241809 else md if d['target_entry']==241808 else {})[d['target_guid']]=f(t)
            elif ty=='taken' and m==g and '241808' in p:
                d=json.loads(p); 
                if d['source_entry']==241808: a=ms.setdefault(d['source_guid'],[f(t),f(t)]); a[1]=f(t)
            elif fe=='death' and ty=='died' and m==g: dead.append(f(t))
    vb=sorted(x for i,x in enumerate(sorted(vb)) if i==0 or x-sorted(vb)[i-1]>1)
    T=[round(i*.1,1) for i in range(int(f(v['last'])*10))]; st={a:[] for a in ms}; W=[]
    ev=sorted([(x,'y') for x in ys.values()]+[(x,'s') for x,e in shiv if e==241808]); st=C.Counter(); i=0; on=False; win=[]
    for t in T:
        while i<len(ev) and ev[i][0]<=t:
            live=[a for a,(b,e) in ms.items() if b-3<=t<=min(e+3,md.get(a,1e9))]
            if ev[i][1]=='y':
                for a in live: st[a]+=1
            elif live: st[max(live,key=lambda a:st[a])]=0
            i+=1
        s=sum(n for a,n in st.items() if ms[a][0]-3<=t<=min(ms[a][1]+.5,md.get(a,1e9)))
        if s>=4 and not on: win.append([t,t]); on=True
        if on: win[-1][1]=t
        if s<4: on=False
    win=[w for w in win if w[1]-w[0]>=2]
    # kept: casts in order, each at the recorded readiness or 27 s after the last one
    new=[]; late=0
    for x in vb:
        x=max(x,(new[-1]+27) if new and late else 0); late=0
        w=next((w for w in win if x<w[0]<x+25),None)
        if w: x=w[0]; late=1
        if not new or x>new[-1]+20: new.append(x)
    cov=lambda V:sum(1 for a,b in win for t in range(int(a*10),int(b*10)) if any(x<=t/10<x+DUR for x in V))/10
    L=sum(b-a for a,b in win); tot[0]+=L; tot[1]+=cov(vb); tot[2]+=cov(new)
    print(k,'windows',[(round(a),round(b)) for a,b in win],'%.0f s, covered as cast %.0f, kept %.0f'%(L,cov(vb),cov(new)),'| casts',len(vb),'kept',len(new),'| deaths',[(round(x),'as cast '+str(any(y<=x<y+DUR for y in vb)),'kept '+str(any(y<=x<y+DUR for y in new))) for x in dead if any(a<=x<=b+1 for a,b in win)])
print('all: %.0f s, as cast %.0f, kept %.0f'%tuple(tot))
