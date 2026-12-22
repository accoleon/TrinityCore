"""The Brewmaster's health walked through a run's hits with the merged rules, its own brews and heals and a healer.
run(r,opt) -> list of (time, cause Counter) deaths and the lowest health per fight.
opt: casts 'log' (the logged brew casts) or 'rules' (the .dsl rows' conditions, the logged Keg Smash, Tiger Palm and dodges giving the
cooldowns back); soothe (Mother's Wrath taken off); nocurse (Insatiable Hunger at one stack at most); heal (reactive healer k/s below 85%)."""
from norm import *
import bisect
K=3430*1.321; CFM=1+.7*.421
REFSW={}
def arms():
    a=collections.defaultdict(list)
    for c,_ in REFS:
        for h in ref(c)['hits']:
            if h['net']>0 and h['sp']: a[h['sp']].append(h['stag']/h['net'])
    return {k:st.median(v)>.55 for k,v in a.items() if len(v)>=3}
ARM=arms()
RAWK={'Thornclaw Gatherer':555,'Earthwhisper Tender':562,'Keen-Eyed Striker':570,'Curious Yearling':283,'Territorial Matriarch':938,'Spirit of Hunger':938,'The Hoardmonger':1178}
OLD={'Thornclaw Gatherer':616,'Earthwhisper Tender':637,'Keen-Eyed Striker':613,'Curious Yearling':335,'Territorial Matriarch':1040,'Spirit of Hunger':1068,'The Hoardmonger':1391}
def fights(r,gap=6):
    out=[];cur=[]
    for h in r['hits']:
        if cur and h['t']-cur[-1]['t']>gap: out.append(cur);cur=[]
        cur.append(h)
    if cur: out.append(cur)
    return out
def run(r,agi=2520.,casts='log',soothe=None,nocurse=True,heal=100e3,scale=1.,plan='dsl',pbmin=.3,cimode='rules',trace=None,lag=1.5,leech=1.,stopdead=True,enr=None,potion=False,brewfx='real',reach=False,fbcd0=360.,merged=True):
    isref=r['ref']; ours_=not isref
    ev=[]
    for f,F in enumerate(fights(r)):
        for h in F: ev.append((h['t'],1,h,f))
    if not r['hits']: return [],{},0,collections.Counter()
    nf=f+1
    for x in r['heals']:
        if x[2] in(383701,216521): continue                 # Gai Plin, Celestial Fortune: computed
        a=x[3]*(leech if x[2]==143924 else 1); ev.append((x[0],0,(x[1],x[2],a),None))
    for t,s in r['casts']:
        if s in(121253,205523,100780,119582,1241059,115203,115399,132578): ev.append((t,2,s,None))
    fbt=[x for x in r['fbc']] if ours_ else [t for t,s in r['casts'] if s==115203]
    ev=[e for e in ev if not(e[1]==2 and e[2]==115203)]+[(t,2,115203,None) for t in fbt]
    if ours_:
        for t,q in r['deaths']: ev.append((t,3,'died',None))
        for a,ro,k,*_ in r['P']['death']:
            if ro=='healer' and k in('died','revived'): ev.append(((a-r['P']['t0'])/1000,3,'h'+k,None))
    ev.sort(key=lambda e:(e[0],e[1]))
    healer=True; hpp=[];tpp=[]
    if reach and ours_:
        t00=r['P']['t0']; hpp=[((a-t00)/1000,x,y) for a,x,y in r['P']['hpos']]; tpp=[(h['t'],h['x'],h['y']) for h in r['hits'] if h.get('x') is not None]
    hpt=[a[0] for a in hpp]; tpt=[a[0] for a in tpp]
    def near(t):
        if not hpt or not tpt: return True
        a=hpp[max(0,bisect.bisect_right(hpt,t)-1)]; b=tpp[max(0,bisect.bisect_right(tpt,t)-1)]
        return math.hypot(a[1]-b[1],a[2]-b[2])<=40
    hp=None; pool=0.; tk=0.; nt=None; last=0; ci=0.;ciend=-1; fb=-1; niu=-1; eodcd=-99; eod=0.;eodend=-1; pur=[]; shuf=-1
    pb=[2,0.]; cic=[2,0.]; bob=0.; fbcd=0.; niucd=0.; lastpot=-999; dead=None; deaths=[]; low={}; src=collections.Counter(); mxr=1465e3; gcd=-1; stackd={}; soc=[0.,0.,0.]; lastres=0; lasth=-1; deadhold=-1; recent=[]
    tot=collections.Counter(); fbgain=[0.]
    def mxn(): return mxr*(1.2 if last_t<fb and brewfx!='none' else 1)
    last_t=0
    def heal_(a,cf=True):
        nonlocal hp
        if hp is None or dead is not None: return
        a*=CFM if cf else 1; m=mxn(); e=min(a,m-hp); hp+=max(0,e); tot['heal']+=max(0,e)
    def hurt(a,t,s,f):
        nonlocal hp,dead,eod,eodend,eodcd,pool,tk
        if dead is not None: return
        if eod>0 and t<eodend: u=min(eod,a); eod-=u; a-=u
        if s=='Stagger': a=min(a,hp-1)   # the tick's spell cannot kill its target
        hp-=a; tot['hurt']+=a
        m=mxn()
        if hp<.4*m and t>eodcd:
            eodcd=t+15; eod=max(.08*m,.3*sum(x for u,x in pur if t-u<=10)); eodend=t+15
        if hp<=0:
            c=collections.Counter()
            for u,n,v in recent:
                if t-u<=15: c[n]+=v
            deaths.append(dict(t=t,f=f,cause=c,src=s,pb=pb[0],ci=cic[0],fbcd=fbcd,fbup=t<fb,bob=bob,pool=pool/m)); dead=t; hp=.0
    def adv(t):
        nonlocal pool,nt,tk,last_t,bob,fbcd,niucd,hp
        if fbgain[0] and t>=fb:
            if hp is not None and dead is None: hp=max(1.,hp-fbgain[0])
            fbgain[0]=0.
        while nt is not None and nt<=t and pool>0:
            d=min(tk,pool); pool-=d; last_t=nt
            hurt(d*(.6 if nt<niu else 1)*(.8 if False else 1),nt,'Stagger',curf); nt+=.5
        dt=t-last_t if False else 0
        last_t=t
    prev=0; curf=0; qs=0.
    def brew(s,t):
        nonlocal pool,tk,ci,ciend,fb,bob,fbcd,niu,niucd,hp
        if hp is None: return
        m=mxn(); tot[s]+=1
        if s==119582:
            c=min(pool,max(.6*pool,.08*m)); pool-=c; tk*=(pool/(pool+c)) if pool+c else 0; pur.append((t,c)); heal_(.25*c); tot['pur']+=c
        elif s==1241059: ci=680e3; ciend=t+16
        elif s==115203:
            if t>=fb and brewfx!='none': fbgain[0]=.2*mxr; hp+=fbgain[0]
            fb=t+15
        elif s==115399: pb[0]=2;pb[1]=0;cic[0]=min(2,cic[0]+1)
        elif s==132578: niu=t+25
    def policy(t,natk):
        """the brew rows' conditions at a decision"""
        nonlocal bob,fbcd,niucd,gcd,lastpot
        if hp is None or dead is not None: return
        m=mxn(); f=hp/m; p=pool/m
        if PLAN(dict(t=t,f=f,p=p,rate=sum(v for u,_,v in recent if t-u<=4)/4/m,natk=natk,fbup=t<fb,ciup=ci>0 and t<ciend,ci=cic[0],fbready=fbcd<=0),plan) and fbcd<=0 and t>=fb: brew(115203,t); fbcd=fbcd0
        if t<gcd: return
        if pb[0]>0 and (p>=pbmin or (p>0 and pb[0]>=2)): pb[0]-=1; brew(119582,t); gcd=t+1.0; return
        if cic[0]>0 and not(ci>0 and t<ciend) and ((f<=.7 or natk>=4 or cic[0]>=2) if cimode=='rules' else CIP(dict(t=t,f=f,p=p,natk=natk,ci=cic[0],rate=sum(v for u,_,v in recent if t-u<=4)/4/m),cimode)): cic[0]-=1; brew(1241059,t); gcd=t+1.; return
        if bob<=0 and pb[0]==0 and cic[0]==0 and not(ci>0 and t<ciend): bob=120.; brew(115399,t); return
        if niucd<=0 and natk>=4: niucd=120.; brew(132578,t); gcd=t+1.
    aps=[h['ap'] for h in r['hits'] if h.get('ap')]; apm=st.median(aps) if aps else 1; agn=agi
    pots=[(a-r['P']['t0'])/1000 for a,ty,q in r['P']['item'] if ty=='used' and q['category']=='damage_potion' and q['item']==241309] if ours_ else []
    pt=0.; keys=collections.deque(); extra=0.; swbase={}
    for t,k,x,f in ev:
        dt=t-pt; pt=t
        # cooldowns
        for c,cd in((pb,16.),(cic,72.)):
            if c[0]<2:
                c[1]+=dt
                while c[0]<2 and c[1]>=cd: c[0]+=1;c[1]-=cd
            else: c[1]=0
        bob-=dt;fbcd-=dt;niucd-=dt; soc[0]-=dt; soc[1]-=dt; soc[2]-=dt
        if dt>6 and hp is not None: pass
        # reactive healer in the gap, in half second steps with the ticks
        if hp is not None and dt>0:
            u=pt-dt
            while u<t:
                v=min(t,u+.5); adv(v)
                if heal and healer and dead is None and hp/mxn()<.85 and near(u): heal_(heal*(v-u))
                u=v
        adv(t)
        if k==3:
            if x=='hdied': healer=False
            elif x=='hrevived': healer=True
            elif x=='died' and stopdead: deadhold=t+8
            continue
        if k==0:
            w,sp,a=x
            if w!='own' and not healer: pass
            heal_(a,sp!=143924)
            continue
        if k==2:
            if x in(121253,205523):
                qs+=5. if x==121253 else 3.
                n_=int(qs/3.); qs-=3.*n_
                if n_ and pool>0: w_=1-.08*n_; tot['qs']+=pool*(1-w_); pool*=w_; tk*=w_
            if x==205523: continue
            if x in(121253,100780):
                red=3. if x==121253 else 1.5
                for c in(pb,cic):
                    if c[0]<2: c[1]+=red
                bob-=red;fbcd-=red
                if x==121253: shuf=t+8
            elif casts=='log': brew(x,t)
            elif x==132578 and False: pass
            continue
        h=x
        if f!=curf or dead is not None and f>dead_f(deaths):
            pass
        curf=f
        if h['mx']:
            b=h['mx']/(1.2 if h['fb'] else 1)
            if b>200e3:
                if nocurse and ours_ and b<1330e3*.84: b=1330e3*.85
                nm=b
                if hp is not None and abs(nm-mxr)>1: hp=max(hp*0+min(hp,nm*(1.2 if t<fb and brewfx!='none' else 1)),1) if nm<mxr else hp+(nm-mxr if nm-mxr<250e3 else 0)
                mxr=nm
        if hp is None: hp=mxr
        if dead is not None:
            if f>deaths[-1]['f']: dead=None; hp=mxr; pool=0.;nt=None;recent.clear()
            else: continue
        if t-lasth>8: hp=max(hp,mxn()*.98) if t-lasth>15 else hp; pool=0. if t-lasth>12 else pool
        lasth=t
        if h['out']!='hit' or h['net']<=0:
            if h['out'] in('dodge','miss'):
                for c in(pb,cic):
                    if c[0]<2: c[1]+=.5
                bob-=.5;fbcd-=.5
            keys.append((t,h['key']))
        else:
            keys.append((t,h['key'])); n=h['net']*scale; name=h['src']+(' swing' if h['sp']==0 else ' '+str(h['sp']))
            if ours_ and h['sp']==0 and merged:
                o=OLD.get(h['src'])
                if o:
                    step=0
                    if h['src']=='Territorial Matriarch':
                        step=max(0,round((h['net']/1e3/o-1)*2)); sd,seen=stackd.get(h['key'],(0,None))
                        if step>sd and seen is None: seen=t
                        if soothe and step>sd and t>=(seen or t)+lag:
                            for i,(cd,mn) in enumerate(soothe):
                                if step-sd>=mn and soc[i]<=0: soc[i]=cd; sd=step; seen=None; tot['soothe']+=1; break
                        stackd[h['key']]=(sd,seen); step=max(0,step-sd)
                        name+=' enraged' if step else ''
                    n=RAWK[h['src']]*1e3*(1+.5*step)*min(1.15,max(.85,1))*scale
                    if h['src'] in('The Hoardmonger',): n=h['net']*.75
            elif isref and enr and h['src']=='Territorial Matriarch' and h['sp']==0: pass
            if t<fb and brewfx!='none': n*=.8
            recent.append((t,name,n)); 
            while recent and t-recent[0][0]>16: recent.pop(0)
            while len(pur)>40: pur.pop(0)
            tot['in']+=n
            m=mxn(); miss=max(0,1-hp/m); agn=agi*h['ap']/apm if h.get('ap') else agn if isref else agi+(590 if any(0<=t-z<30 for z in pots) else 0)
            rt=agn*1.13*1.1*(3.43 if h['shuf'] else 1)*(1+.8*miss)
            sh=rt/(rt+K); arm=h['sp']==0 or ARM.get(h['sp'],bool(h['sch']&1)); sh=sh if arm else sh*.58
            if h['sp']==0 or h['stag']>0 or arm: s=n*sh
            else: s=n*sh
            pool+=s; tk=pool/20
            if nt is None or nt<t: nt=t+.5
            d=max(0,n-s-h['oabs'])
            if ci>0 and t<ciend: u=min(ci,.3*d); ci-=u; d-=u; tot['ci']+=u
            hurt(d,t,name,f)
        while keys and t-keys[0][0]>3: keys.popleft()
        if casts=='rules': policy(t,len({b for a,b in keys}))
        if hp is not None and dead is None: low[f]=min(low.get(f,9),hp/mxn())
        if potion and dead is None and hp/mxn()<.25 and t-lastpot>300: lastpot=t; heal_(547e3)
    return deaths,low,nf,tot
def dead_f(d): return d[-1]['f'] if d else -1
def CIP(s,mode):
    if mode=='hurt': return s['f']<=.7
    if mode=='half': return s['f']<=.5 or s['ci']>=2 and s['f']<=.8
    if mode=='rate': return s['rate']>.3 or s['f']<=.7
    return True
def PLAN(s,plan):
    if plan=='dsl':   # row: 35 percent, or the projection deadly within the horizon
        return s['f']<=.35 or s['f']-s['rate']*.3*2.5-s['p']*.1<=.05
    if plan=='early': return s['f']<=.6 and s['rate']>.25
    if plan=='none': return False
    return plan(s)
if __name__=='__main__':
    for c,n in REFS:
        r=ref(c)
        for kw in(dict(casts='log',heal=0),dict(casts='log',heal=0,agi=2580.),dict(casts='log',heal=50e3),dict(casts='log',heal=100e3),dict(casts='rules',heal=0),dict(casts='rules',heal=100e3)):
            d,low,nf,tot=run(r,**kw); print(n,kw,'deaths',[(round(x['t']),x['cause'].most_common(2)[0][0]) for x in d],'fights',nf,'lowest',sorted(round(v,2) for v in low.values())[:6],{k:round(v/1e6) if v>1e5 else v for k,v in tot.items()})
        rec=0 and min((x['hp']/x['mx'],x['t']) for x in r['hits'] if x['hp'] and x['mx']); print('  logged lowest',rec)
