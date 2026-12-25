"""Projected against real time to death of the creatures fought at every overlap beside 3 or more: the server's projected fight replayed on the rows."""
import sqlite3,json,sys,math,statistics as st
T='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
def cases(sets=('nh','nj','nl')):
    out=[]
    for n in sets:
        db=sqlite3.connect(f'file:{T}{n}.sqlite?mode=ro' if len(n)==2 else f'file:{n}?mode=ro',uri=True)
        run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
        for i,r,s in db.execute('select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id',(run,)).fetchall():
            caps=[(t,json.loads(p)) for t,p in db.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='capacity' order by t",(run,i))]
            caps=[c for c in caps if c[1].get('result')=='decide']
            deaths=[t for t, in db.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died'",(run,i))]
            for t,p in db.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='leftover' and t between ? and ? order by t",(run,i,s+20000,s+260000)).fetchall():
                p=json.loads(p)
                if p.get('result')!='overlap' or (p.get('creatures') or 0)<3 or p.get('boss'): continue
                C=[]
                for u,b,e in db.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)',(run,i,t,t)).fetchall():
                    S=db.execute('select t,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by t',(run,i,u,t-9000,t+400)).fetchall()
                    if not S: S=db.execute('select t,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1',(run,i,u,t)).fetchall()
                    if not S or S[-1][2]<1e6: continue
                    old=[x for x in S if x[0]<=t-5000]; a=old[-1] if old else S[0]
                    C.append(dict(hp=S[-1][1],mx=S[-1][2],rate=max(0,a[1]-S[-1][1])/max(1,(S[-1][0]-a[0])/1000),life=((e or 9e15)-t)/1000))
                near=[c for c in caps if -200<=c[0]-t<=2500]; row=near[0][1] if near else None
                last=[c for c in caps if c[0]<=t+2500]
                base=row or (last[-1][1] if last else None)
                if not C or not base: continue
                nn=row['chosen'] if row else p['beside']; walk=p['beside_yd']/7
                nd=[d for d in deaths if t<d<t+90000]
                out.append(dict(set=n[-2:],route=r[4:],inst=i,at=(t-s)/1000,C=C,row=base,own=bool(row),new=nn,walk=max(0,(p['beside_yd']-30)/8),yd=p['beside_yd'],draw=row['proj_draw_s'] if row else walk+4,p=p,deaths=len(nd),wipe=len(nd)>=4))
    return out
def real(c,share=.75):
    l=sorted(x['life'] for x in c['C']); return l[math.ceil(share*len(l)-1e-9)-1]
def over(row,run): g=.5; return (1+g*run)/(1+g*.34)
def sim(c,w1=.45,w2=1.0,scale='model',dt=.5):
    row=c['row']; a=row['aoe_exp']; hp=[x['hp'] for x in c['C']]; n0=len(hp)
    runs=c['row'].get('burst_runs',0) if c['own'] else 0; ll=c['row'].get('lust_left_s',0) if c['own'] else 0
    ready=c['row'].get('burst_ready',0)
    d1=row['d1']
    pace0=n0**a*(1.3 if ll>0 else 1)*over(row,max(.34,runs))
    meas=sum(x['rate'] for x in c['C'])
    if scale=='meas': d1=meas/pace0
    if scale=='min': d1=min(d1,meas/pace0)
    dead=[None]*n0; t=0
    while t<200:
        live=[i for i in range(n0) if hp[i]>0]
        if not live: break
        stand=t>=c['draw']; n=len(live)+(c['new'] if stand else 0)
        r=runs if t<12 else 0
        o=over(row,min(1,ready+r)) if stand and t<c['draw']+20 else over(row,max(.34,r))
        d=d1*n**a*(1.3 if t<ll else 1)*o*(w1 if t<c['walk'] else w2 if not stand else 1)
        foc=max(live,key=lambda i:hp[i])
        for i in live: hp[i]-=d*.7/n*dt
        if not stand: hp[foc]-=d*.3*dt
        t+=dt
        for i in live:
            if hp[i]<=0: dead[i]=t
    l=sorted(200 if x is None else x for x in dead); return l[math.ceil(.75*n0-1e-9)-1], meas/(row['d1']*pace0)
if __name__=='__main__':
    cs=cases(sys.argv[1:] or ('nh','nj','nl'))
    for c in cs:
        print(c['set'],c['route'],c['inst'],f"{c['at']:.0f}s n {len(c['C'])} pct {sum(x['hp']/x['mx'] for x in c['C']):.1f} new {c['new']} walk {c['walk']:.0f} draw {c['draw']:.0f} own {int(c['own'])} old said {c['p']['fought_s']:.0f} real {real(c):.0f} |",*(f"{k}:{sim(c,*v)[0]:.0f}" for k,v in dict(m1=(.45,1.),m2=(.45,.15),s1=(.45,.15,'meas'),mn=(.45,.15,'min'),lo=(.3,.1),).items()),f"meas/model {sim(c)[1]:.2f} wipe {int(c['wipe'])}")
