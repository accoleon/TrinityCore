"""Replay of the changed rules over our Effigies (R.pkl, rows.pkl): the life of each Effigy as a chain summon -> cleave range / first damage -> dead, and its finished
casts, then the Insatiable Hunger casts alive at each Feast of Misery. Models:
  log       the logged casts and deaths
  fit       the old rules re-simulated (summon at 0-1 yd, first cast at once, away Effigies after the Spirit): checks the model against the log
  sql       fit + the retail cast timer (2.0 s, then 6.1 s)
  ring      sql + the retail 11-12 yd summon, OLD tank and target rules (the fidelity fixes alone)
  new       sql + ring + the new tank and target rules
What the model takes from the log: when the members are alive, the damage a second by living damage dealers, the Spirit's death, the tank's position."""
import pickle,collections,math,random,bisect,statistics as st,sys
from table import O,R,md,pc
rows={(r['d'],r['k'],r['guid'],r['ts']):seq for r,seq in pickle.load(open('../scratch/rows.pkl','rb'))}
H=3533209.; RATE={3:572e3,2:572e3*2/3,1:572e3/3}      # share.txt: 572k/s with all alive (3 damage dealers); the rest in proportion
PACE=3.0; RUN=7.0; CLEAVE=9.0                          # tank walk yd/s, member run yd/s, 8 yd + the Effigy's combat reach 1
BLOCK=120/144.                                         # stack_blocked per stack_immobile in the four archives (old rule: the tank gives the Effigy up)
STANDSHARE=.55                                         # share of Effigies summoned in a stand's window (standat1.txt rows with a stand)
RATES=[]                                               # per logged Effigy with every dealer alive: damage a second while ordered, over the median
for r_,q_ in pickle.load(open('../scratch/rows.pkl','rb')):
    a_=[i for i,x in enumerate(q_) if x[0]=='near, all alive, ordered']
    if len(a_)>=3 and r_['killed'] and r_['life']<=15: RATES.append(sum(z[3] for z in r_['dm'])/(r_['dm'][-1][0]-r_['dm'][0][0]+500)*1000)
MED=st.median(RATES)
BLOCKED_NEW=float(sys.argv[1]) if len(sys.argv)>1 else .15
def dealers(cls_alive): return max(0,min(3,cls_alive-2))
def sim(r,seq,mode,rnd):
    """-> (end second or None, cast finish seconds)"""
    ring=mode in('ring','new'); new=mode=='new'; first,per=(2.05,6.1) if mode in('sql','ring','new') else (0.,6.25)
    d0=next((s[3] for s in seq[:4] if s[3] is not None),None)
    if d0 is None: d0=4. if ring else 3.7
    if ring and d0<=12:                                # the ring round the Spirit, the tank d0 from the Spirit
        a=rnd.uniform(0,2*math.pi); rad=rnd.uniform(11,12); d0=math.hypot(rad*math.cos(a)-min(d0,4),rad*math.sin(a))
    stand=rnd.random()<STANDSHARE
    # the tank walks: old only at a stand and unless a step is refused; new in every fight, refused steps go round (a share still stays blocked)
    walks=d0<=30 and ((stand and rnd.random()>BLOCK) if not new else rnd.random()>BLOCKED_NEW)
    sd=[(t-r['ts'])/1000 for t in r['sdead']]; sd=min(sd) if sd else 1e9
    hp=H; k_=rnd.choice(RATES)/572e3; went=False; hit0=None
    for s in range(0,200):
        if s>=len(seq): alive=seq[-1][4]; tk=seq[-1][3]
        else: alive=seq[s][4]; tk=seq[s][3]
        n=dealers(alive)
        d=max(2.5,d0-PACE*max(0,s-.5)) if walks and tk is not None else d0
        if n==0 or alive<=1: continue
        near=d<=CLEAVE
        go=near or s>=sd                                # in the stack's cleave, or nothing ranked before it
        if new and not go:
            w=max(0,d-3)/RUN; nf=max(2,r.get('nf',5)); k=hp/(RATE[n]); arr=(d-CLEAVE)/PACE if walks else -1; wait=sd-s if sd<1e8 else 40.
            if arr>=0: wait=min(wait,arr)
            nx=8.05-s if s<8.05 else 6.1-((s-8.05)%6.1)
            def f(x): return 15*sum(min(1+(x*q-nx)//6.1,4) if x*q>=nx else 0 for q in(.7,.85,1,1.15,1.3))/5
            go=went or f(w+k)+(min(2*w,arr) if arr>=0 else 2*w)*.3*nf<f(wait+min(w,1.)+k)
            if go and not went: went=True; hit0=s+w
        if go and hit0 is None: hit0=s+max(0,d-3)/RUN
        if go and s+1>hit0: hp-=k_*RATE[n]*min(1,s+1-hit0)
        if hp<=0:
            e=s+1+hp/(k_*RATE[n]); return e,[first+6.0+per*i for i in range(40) if first+6.0+per*i<=e]
    return None,[first+6.0+per*i for i in range(40) if first+6.0+per*i<=min(180,len(seq) if r['killed'] else r['life']+1)]
def feasts():
    import sqlite3
    F=collections.defaultdict(list)
    for d in O:
        c=sqlite3.connect(f'../scratch/{d}.sqlite')
        for r,g,t in c.execute("select run_id,b.name,t from event e join bot b using(guid) where subsystem='Combat' and feature='damage' and type='taken' and payload like '%\"spell\":1238725,%' order by t"):
            q=F[(d,(r,g[-2:]))]
            if q and t-q[-1][0]<5500: q[-1][1].add(g)
            else: q.append((t,{g}))
    return F
if __name__=='__main__':
    print('rate while ordered, all alive, k/s: median',round(MED/1e3),'n',len(RATES),'; share of the new rule\'s walks taken as blocked',BLOCKED_NEW)
    for r in R:                                        # the enemies the party hit in the Effigy's first 12 s
        v=O[r['d']]['other'].get(r['k'],[]); i=bisect.bisect_left(v,(r['ts'],)); s_=set()
        while i<len(v) and v[i][0]<r['ts']+12000: s_.add((v[i][2],v[i][3])); i+=1
        r['nf']=len(s_)+1
    F=feasts(); rnd=random.Random(1903); N=20; res={}
    for mode in('log','fit','sql','ring','new'):
        L=[];C=collections.defaultdict(list);kills=0;tot=0;alive_c=0
        for rep in range(1 if mode=='log' else N):
            for r in R:
                seq=rows.get((r['d'],r['k'],r['guid'],r['ts']))
                if not seq: continue
                if mode=='log': e=r['life'] if r['killed'] else None; cs=[(t-r['ts'])/1000 for t in r['c']]
                else: e,cs=sim(r,seq,mode,rnd)
                wiped=sum(s[4]<=1 for s in seq[:15])>=8
                if not wiped:
                    tot+=1; L.append(e if e else 999); kills+=bool(e)
                    alive_c+=sum(1 for x in cs if seq[min(int(x),len(seq)-1)][4]>=2)
                for x in cs: C[(rep,r['d'],r['k'])].append(r['ts']+x*1000)
        n=len(range(1 if mode=='log' else N)); h=collections.Counter()
        for rep in range(n):
            for (d,k),v in F.items():
                T=sorted(C.get((rep,d,k),[]))
                for t,who in v:
                    if len(who)>=3: h[min(4,bisect.bisect_right(T,t)-bisect.bisect_left(T,t-25000))]+=1/n
        q=sum(h.values())
        print('%-5s Effigies %d  life med %.1f p75 %.1f p90 %.1f | finished casts each, 2+ alive %.2f | casts in the 25 s before a Feast: 0 %.0f%%  1 %.0f%%  2 %.0f%%  3+ %.0f%%  (Feasts %d)'%(mode,tot/n,md(L),pc(L,.75),pc(L,.9),alive_c/tot,100*h[0]/q,100*h[1]/q,100*h[2]/q,100*(h[3]+h[4])/q,q))
