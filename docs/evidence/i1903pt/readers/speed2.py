from plib import *
# gathers whose stand is at the puller (kind tank): members' place and pace while the tank walks 5+ yd a second
L=C.defaultdict(list);ST=C.defaultdict(lambda:[0,0,0]);J=C.defaultdict(list);EPI=C.defaultdict(list)
SH=C.defaultdict(list)
for t,p in db.execute("select t,payload from event where run_id=3 and feature='shelter'"):
    j=json.loads(p);SH[j.get('instance_id')].append((t,j.get('phase')))
for k,P in PR.items():
    kd=[(t,c['kind']) for t,c in P['chain'] if c['result']=='stand_plan'];bt=[t for t,c in P['chain'] if c['result']=='begin']
    sh=[t for t,_ in SH[P['inst']]]
    for r in P['sp'][::2]:
        if not(r[1]<-1 and r[3]=='no_window'): continue
        t=r[0];kk=[x for x in kd if x[0]<=t+50]
        if not kk or kk[-1][1]!='tank': continue
        a=pos(P['m']['DeathKnight-Blood'],t,600);b=pos(P['m']['DeathKnight-Blood'],t+1000,600)
        if not a or not b or d2(*a,*b)<5: continue
        i=bisect.bisect_left(sh,t-10000);z='squall' if i<len(sh) and sh[i]<t+10000 else 'free'
        b0=max((x for x in bt if x<=t),default=0);age=(t-b0)/1000;ag='0-4 s of the gather' if age<4 else '4+ s'
        for s,m in P['m'].items():
            if s=='DeathKnight-Blood': continue
            c=pos(m,t,600);d=pos(m,t+1000,600)
            if not c or not d or d2(*c,*a)>150: continue
            y=d2(*c,*a);L[s,z,ag].append(y);v=d2(*c,*d);q=ST[s,z,ag];q[0]+=1;q[1]+=v<2;q[2]+=v
            if y>30 and v<2 and z=='free': EPI[k,int(t//10000)*10].append((s[:3],round(y)))
for z,v in sorted(L.items()): print(z,len(v),'yd behind',[round(x) for x in S.quantiles(v,n=4)],'standing %.0f%%'%(100*ST[z][1]/ST[z][0]),'yd/s %.1f'%(ST[z][2]/ST[z][0]))
for z,v in sorted(EPI.items(),key=lambda q:-len(q[1]))[:14]: print(z,len(v),v[:10])
