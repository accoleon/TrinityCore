"""every recorded refusal of pack 28: the wind rule and the projection (row 480k, scatter 0.35) at that second; the first second both let it go, and when the Squall was hit"""
import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pd/tree/docs/evidence/i1903nt/readers')
import mj,replay as R, scat as S, collections as C
ALL=R.load('no','nb','mj'); R.health(ALL)
for P in mj.load('/tmp/pk',['aa','ab','ac','ad']):
    s=P['s']; ev=P['ev']; full={}; kill={}; first={}; ent={}
    dm=[e for e in ev if e[2]=='damage' and e[3] in('done','white','pet_white') and e[4].get('target_guid')]
    for e in dm:
        g=e[4]['target_guid']; ent[g]=e[4].get('target_entry'); first.setdefault(g,e[0])
        if e[4].get('killed'): kill[g]=e[0]
    hit=min(first[g] for g in first if ent[g]==250478)
    sh=[(e[0],e[4]['ms_until_wind']/1e3,0) for e in ev if e[2]=='shelter' and 'ms_until_wind' in e[4]]
    ok=None; k=R.mult(20)/R.mult(24)
    for e in ev:
        if e[2:4]!=('pull','leftover') or '28:' not in str(e[4].get('why')) or e[0]>hit: continue
        t,d=e[0],e[4]; M=[x for x in ALL if x['src']=='no' and x['group'][-1]=='1234'['aa ab ac ad'.split().index(s)] and x['at']<=t]
        if not M: continue
        T=[]
        for g,a in first.items():
            if a<=t<kill.get(g,-1) and ent[g] in R.SEED and ent[g]!=250478 and t-max(x[0] for x in dm if x[4]['target_guid']==g and x[0]<=t)<12:
                T.append([max(1e5,sum(x[4].get('amount',0) for x in dm if x[4]['target_guid']==g and x[0]>t)),ent[g],*(v*k for v in R.SEED[ent[g]]),0.,1.,0.])
        T.append([27e6*k,250478,104463*k,480e3*k,808e3*k,d['beside_yd']/8,0.,0.])
        x,q=R.project(S.libs['0.35'],M[-1],sorted(T,key=lambda x:x[5]),cut=False)
        b=[z for z in sh if z[0]<=t]; 
        t0,w,c=b[-1]; until=w-(t-t0); 
        while until<-11.2: until+=50
        need=d['beside_yd']*1.05/7+6; wind=until>=need; fit=x<=.20
        if wind and fit and ok is None: ok=t
        print(s,'%.0f'%t,d['why'],'yd %.0f'%d['beside_yd'],'wind in %.0f s, needs %.0f'%(until,need),'chance %.2f'%x,'GOES' if wind and fit else '')
    print('   ',s,'Squall hit at %.0f'%hit,'goes from',ok and round(ok),'arrives about',ok and round(ok+15),'earlier by',ok and round(hit-ok-15))
