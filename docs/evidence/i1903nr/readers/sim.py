"""sim.py: the party rows of the Lightsmith played against the recorded lowest health of a key (or the log): one cast per global cooldown, casts a combat minute before and after.
Health is the recorded one: a heal does not change it, so the counts say what the row order does with the same need, not what the need becomes.
Before, Judgment with Infusion of Light asks for the enemy's health of 90 % and more, taken as 15 % of the casts. Constants: Judgment recharge from the least recorded gap without a Holy Shock (4.5 s), Holy Shock 2 charges, Divine Purpose 1 in 3 spenders (log 163 of 502), an Infusion from Holy Light (2 charges) and
from each armament that fades from the paladin (after) ; armaments 48 s less 3 s an Infusion spent (before and after). A quarter of the instants of time is lost to walking, dispels and defensives (BUSY)."""
import sys,random,collections as C,bisect,statistics as st
import ev,keys
GCD=1.2
def play(F,low,new,seed,busy,wings):
    R=random.Random(seed); n=C.Counter(); waste=C.Counter(); hp=0;inf=0;dp=0;hand=0;jt=0;hs=[0,0];arm=[0,0];kind=0;fade=[];free=0;aw=-99;mana=100.;ms=[]
    HSR=6.0
    for a,b in F:
        t=a
        while t<b:
            now=[x for x in fade if x<=t]
            for x in now: inf=min(2,inf+2)
            fade=[x for x in fade if x>t]
            if R.random()<busy: t+=GCD; mana=min(100,mana+.8*GCD); continue
            l=low(t); pr=l-max(0,R.gauss(4,4)); inaw=t<aw+18
            ready_j=t>=jt; ready_h=min(hs)<=t; ready_a=min(arm)<=t; c=None; dur=GCD
            def gain(k,s):
                nonlocal hp
                waste[s]+=max(0,hp+k-5); hp=min(5,hp+k)
            if wings and t-aw>=93: aw=t; hand=2; n['Avenging Wrath']+=1; \
                (fade.append(t+20) if new else None)
            sp=hp>=3 or dp>t
            if sp and pr<(70 if new else 60): c='Word of Glory'
            elif new and ready_a and hp<=2: c='Holy Armaments'
            elif new and inaw and ready_j and hp<=3 and l>=60: c='Hammer of Wrath'
            elif hand and pr<90 and (not new or not inf or pr<60) and inaw: c='Holy Light'; hand-=1
            elif inf and hp<5 and pr<90: c='Flash of Light'
            elif ready_j and l>=60 and (not inf or (l>=80 if new else R.random()<.15)) and (not new or hp<=3 or (hp==4 and not inf)): c='Hammer of Wrath' if inaw else 'Judgment'
            elif sp and l>=60: c='Shield of the Righteous'
            elif mana>=30 and hp<3 and not inf and pr<90: c='Holy Light'; dur=1.7
            elif ready_h and l>=60 and hp<5: c='Holy Shock'
            elif hp>=5 and pr<95: c='Word of Glory'
            elif ready_h and pr<90: c='Holy Shock'
            elif pr<50: c='Flash of Light'
            elif not new and ready_a: c='Holy Armaments'
            elif ready_j: c='Hammer of Wrath' if inaw else 'Judgment'
            elif hp<5: c='Flash of Light'
            if c:
                n[c]+=1
                if c in('Word of Glory','Shield of the Righteous'):
                    if dp>t: dp=0; n['free']+=1
                    else: hp-=3
                    if R.random()<.33: dp=t+12
                    mana+=1.8 if c[0]=='S' else -.6
                elif c=='Holy Armaments':
                    gain(3,c); i=arm.index(min(arm)); arm[i]=max(max(arm),t)+48; fade.append(t+20)
                elif c in('Judgment','Hammer of Wrath'):
                    k=2 if inf else 1
                    if inf: inf-=1; arm[arm.index(max(arm))]-=3
                    gain(k,c); jt=t+4.5; mana-=.6
                elif c=='Holy Shock': gain(1,c); i=hs.index(min(hs)); hs[i]=max(max(hs),t)+HSR; jt-=1.5 if new else 0; mana-=1
                elif c=='Flash of Light':
                    if inf: inf-=1; arm[arm.index(max(arm))]-=3
                    gain(1,c); mana-=.6
                elif c=='Holy Light': gain(1,c); inf=2; mana-=9.4 if dur>GCD else 4.7
            else: n['idle']+=1
            t+=dur; mana=min(100,mana+.8*dur); ms.append(mana)
    return n,waste,ms
def series(hp,F):
    hp.sort(); cur={}; T=[];V=[]
    for t,m,v in hp:
        if v<=0: cur.pop(m,None)
        else: cur[m]=v
        T.append(t);V.append(min(cur.values()) if cur else 100)
    return lambda t:V[max(0,bisect.bisect_right(T,t)-1)] if T else 100
if __name__=='__main__':
    tot={False:C.Counter(),True:C.Counter()};W={False:C.Counter(),True:C.Counter()};rec=C.Counter();M=0;mn={False:[],True:[]}
    B=float(sys.argv[1]) if len(sys.argv)>1 else .1
    for P in ev.load():
        o=keys.build(P); g=P['g']; hp=[]
        if P['s']=='bb': continue
        for e in P['ev']:
            t,w,f,y,d=e[:5]
            if t>o['end']: break
            if f=='damage' and y=='taken' and w in P['mem']: hp.append((t,w,100*d['hp']/d['max_hp']))
            elif f=='heal' and y=='done' and str(d.get('target_guid','')).startswith('Player') and d.get('target_max_hp'): hp.append((t,int(d['target_guid'].split('-')[-1],16),100*d['target_hp']/d['target_max_hp']))
            elif w==g and f=='rotation' and y in('cast_verified','cast_unverified') and any(a<=t<=b for a,b in o['fights']):
                import hp as H; rec[H.NAME.get(d['spell'],'Avenging Wrath' if d['spell']==31884 else 'other')]+=1
        M+=sum(b-a for a,b in o['fights'])/60; low=series(hp,o['fights'])
        for new in(False,True):
            n,w,ms=play(o['fights'],low,new,7,B,True); tot[new].update(n);W[new].update(w);mn[new].append((round(st.mean(ms)),round(min(ms))))
    print('combat minutes',round(M,1),'| a combat minute: recorded, simulated before, simulated after')
    for k in sorted(set(tot[False])|set(tot[True])|set(rec),key=lambda k:-rec[k]): print(f"{k:26}{rec[k]/M:6.2f}{tot[False][k]/M:7.2f}{tot[True][k]/M:7.2f}")
    print('Holy Power wasted a minute before',{k:round(v/M,2) for k,v in W[False].items() if v},'after',{k:round(v/M,2) for k,v in W[True].items() if v}); print('mana mean, least per key before',mn[False],'after',mn[True])
