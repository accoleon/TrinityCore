"""Death table: every tank death of the archives with its last 15 s."""
from norm import *
import sys
BASE=1330e3
def cd_fb(r,t):
    """seconds of Fortifying Brew's cooldown left at t: 360 s less the brew reductions since its last cast"""
    c=[x for x in r['fbc'] if x<=t]
    if not c: return 0
    c=c[-1]; left=360-(t-c)
    for u,s in r['casts']:
        if c<u<=t: left-=3 if s==121253 else 1.5 if s==100780 else 0
    left-=.5*sum(1 for h in r['hits'] if c<h['t']<=t and h['out'] in('dodge','miss'))
    return max(0,left)
def charges(r,t,sp,cd,mx,bob):
    ev=sorted([(u,0) for u,s in r['casts'] if s==sp and u<=t]+[(u,1) for u,s in r['casts'] if s==121253 and u<=t]+[(u,2) for u,s in r['casts'] if s==100780 and u<=t]+[(u,3) for u,s in r['casts'] if s==115399 and u<=t]+[(h['t'],4) for h in r['hits'] if h['out'] in('dodge','miss') and h['t']<=t]+[(t,9)])
    ch=mx;pr=0;last=0
    for u,k in ev:
        pr=0 if ch>=mx else pr+u-last+{1:3,2:1.5,4:.5}.get(k,0); last=u
        while ch<mx and pr>=cd: ch+=1; pr-=cd
        if k==3: ch=mx if bob>1 else min(mx,ch+1)
        if k==0: ch=max(0,ch-1)
    return ch
def rows(L):
    X=[]
    for r in L:
        for t,q in r['deaths']:
            w=[h for h in r['hits'] if t-15<=h['t']<=t+.05]; tk=[x for x in r['ticks'] if t-15<=x[0]<=t+.05]
            P=r['P']; ms=P['t0']+t*1000; boss=[e[3] for e in P['enc'] if e[4]<=ms<=(e[5] or 1<<62)] or (['The Hoardmonger'] if q['killer_entry']==241812 else [])
            last={}
            for a,ro,k,*_ in P['death']:
                if a<ms: last[ro]=(k,(ms-a)/1000)
            down=[ro for ro,(k,_) in last.items() if k in('died','held') and ro!='tank' and not k=='revived']
            down=[ro for ro in mem if ro!='tank' and next((k for a,x,k,*_ in reversed(P['death']) if x==ro and a<ms and k in('died','revived')),'revived')=='died'] if (mem:=P['mem']) else []
            by=collections.Counter()
            for h in w: by[(h['src']+' swing') if h['sp']==0 else (h['src'],h['sp'])]+=h['net']
            tot=sum(by.values()) or 1; mat=sum(h['net'] for h in w if h['src']=='Territorial Matriarch' and h['sp']==0 and h['net']>1.35*1040e3)
            mx=[h['mx'] for h in w][-1] if w else BASE; fbup=any(0<=t-c<15.2 for c in r['fbc']); b=mx/(1.2 if fbup else 1)
            heal=[x for x in r['heals'] if t-15<=x[0]<=t and x[1]!='own']; hp=P['hpos']; tp=[(h['t'],h['x'],h['y']) for h in w if h.get('x') is not None]
            d=None
            if tp and hp:
                z=min(hp,key=lambda a:abs(a[0]-(P['t0']+tp[-1][0]*1000))); d=math.hypot(z[1]-tp[-1][1],z[2]-tp[-1][2])
            pool=[c for c in r['clears'] if c[0]<=t]; pb=[c for c in pool if c[1]==119582 and t-15<=c[0]]
            aw=lambda a,b2:sum(1 for h in w if a<=t-h['t']<=b2)
            back=min([t-(a-P['t0'])/1000 for a,x,k,*_ in P['death'] if x=='tank' and k=='revived' and a<ms] or [999])
            X.append(dict(id=r['id'],t=t,boss=boss,down=down,mx=mx,curse=b<BASE*.9*.95,fbup=fbup,fbcd=cd_fb(r,t),ci=charges(r,t,1241059,72,2,1),ciup=any(0<=t-u<16 for u,s in r['casts'] if s==1241059),pb=charges(r,t,119582,16,2,2),pbn=len(pb),pbpool=[c[3]/mx for c in pb],by=by,tot=tot,mat=mat/tot,src=len({h['key'] for h in w if h['sp']==0}),sw=sum(h['sp']==0 for h in w),sws=sum(h['net'] for h in w if h['sp']==0)/tot,tick=sum(x[1] for x in tk),direct=sum(h.get('rem',0) for h in w),heal=sum(x[4] for x in heal),healn=len(heal),d=d,back=back,killer=q['killer_name'],shuf=sum(h['shuf'] for h in w)/max(1,len(w)),r=r,hpb=w[-1]['hp'],pot=[(a-P['t0'])/1000 for a,ty,q2 in P['item'] if ty=='used' and q2['category']=='heal_potion' and a<=ms]))
            x=X[-1]
            b0=round((1-min(1,b/ (BASE*(1.1 if b>BASE*1.02 else 1))))/.15)
            alive=4-len(down); h_dead='healer' in down
            x['stk']=b0
            x['cls']=('boss, ' if boss else 'trash, ')+('nobody else alive' if alive==0 else 'healer dead' if h_dead else 'maximum health cut' if b<.75*BASE else 'enraged Matriarch' if x['mat']>=.3 else 'healer alive')
    return X
if __name__=='__main__':
    sets=sys.argv[1:] or ['dd','df','dg','dn']; X=rows(load(sets)); c=collections.defaultdict(list)
    for x in X: c[x['cls']].append(x)
    m=lambda v:st.median(v) if v else 0
    print(len(X),'deaths')
    for k,L in sorted(c.items(),key=lambda z:-len(z[1])):
        print(f"{k:32s} n {len(L):3d} | 15 s: swings {100*m([x['sws'] for x in L]):.0f}% of intake, intake/max hp {m([x['tot']/x['mx'] for x in L]):.1f}, ticks/mx {m([x['tick']/x['mx'] for x in L]):.1f}, attackers {m([x['src'] for x in L]):.0f}, cursed {sum(x['stk']>=1 for x in L)}, Matriarch>=30% {sum(x['mat']>=.3 for x in L)} | FB up {sum(x['fbup'] for x in L)} ready unused {sum(not x['fbup'] and x['fbcd']<=0 for x in L)} | CI up {sum(x['ciup'] for x in L)} ready {sum(x['ci']>0 and not x['ciup'] for x in L)} | PB in 15 s {m([x['pbn'] for x in L]):.0f} at pool {m([y for x in L for y in x['pbpool']]):.2f} mx, charge left {sum(x['pb']>0 for x in L)} | potion in 5 min {sum(any(x['t']-p<300 for p in x['pot']) for x in L)} | healer heals {m([x['healn'] for x in L]):.0f}, k {m([x['heal'] for x in L])/1e3:.0f}, dist {m([x['d'] for x in L if x['d'] is not None]):.0f}, >40yd {sum((x['d'] or 0)>40 for x in L)} | Shuffle {100*m([x['shuf'] for x in L]):.0f}%")
    by=collections.Counter()
    for x in X:
        for k,v in x['by'].items(): by[k]+=v
    T=sum(by.values()); print('intake of the last 15 s by source:',[(k,f'{100*v/T:.1f}%') for k,v in by.most_common(14)]); print('ticks taken',sum(x['tick'] for x in X)/sum(x['tick']+x['direct'] for x in X))
