"""line.py FILE.sqlite...: danger lines, bars and the health a press asks for, played over the forecasts of our keys (`defensive_forecast`, one in about 3 s; members but the tank).
The rule is that of `BotDefensiveValue::Choose`, health and hits are the recorded ones (they hold what was pressed then). Columns: presses a minute of forecast by specialization over the logged rate,
the loss landed in the 3 and 8 s after a press, damage taken off (percent of maximum health a minute), presses whose member stands over 60 % after 3 s; falls below 25 %: under a press, with one still ready, none ready; deaths likewise."""
import sqlite3,json,sys,collections as C,statistics as S,bisect
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/i1903vx-work/py')
OWN={71:[(118038,.30,8,85)],261:[(5277,.20,10,110),(1966,.40,6,15)],262:[(108271,.40,12,90)],65:[(498,.20,8,42)]}
LOGS={71:.34,261:2.10,262:.35,65:.54}
M=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f); spec=dict(c.execute('select guid,spec from keystone_member')); H=C.defaultdict(list); K=C.defaultdict(list); hp=C.defaultdict(list)
    for t,g,p,k in c.execute('select t,guid,100.0*(health_removed+absorbed+blocked)/max_hp,killed from damage_taken where max_hp>0 and spell!=6940 order by t'):
        if spec.get(g) in OWN:
            H[g].append((t,p or 0))
            if k: K[g].append(t)
    for t,g,h,m in c.execute('select t,guid,hp,max_hp from member_sample where max_hp>0 order by t'):
        if spec.get(g) in OWN: hp[g].append((t,100*h/m))
    Q=C.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where type='defensive_forecast' order by t"):
        if g in H: j=json.loads(p); Q[g].append((t,j['ahead_pct'],j['ahead_3s_pct']))
    for g,q in Q.items():
        T=[x[0] for x in H[g]]; cum=[0]
        for x in H[g]: cum.append(cum[-1]+x[1])
        L=lambda a,b:cum[bisect.bisect_left(T,b)]-cum[bisect.bisect_left(T,a)]
        ht=[x[0] for x in hp[g]]; hh=lambda t:hp[g][max(0,bisect.bisect_right(ht,t)-1)][1]
        fell=[t for (t0,a),(t,b) in zip(hp[g],hp[g][1:]) if a>=25>b>0]; fell=[t for i,t in enumerate(fell) if not i or t-fell[i-1]>10000]
        M.append((spec[g],[(t,a,a3,hh(t),L(t-3000,t),L(t,t+3000),L(t,t+8000)) for t,a,a3 in q],fell,K[g]))
def sim(line,share,low,after,usual_danger=25):
    n=C.Counter(); sec=C.Counter(); L3=[]; L8=[]; off=0; high=0; F=C.Counter(); D=C.Counter()
    for sp,q,fell,dead in M:
        t0=q[0][0]; blocks=C.defaultdict(float); back={o[0]:0 for o in OWN[sp]}; until=0; seen=-1; us={}; sec[sp]+=len(q)*3; P=[]
        for t,a,a3,h,l3,n3,n8 in q:
            b=(t-t0)//5000
            if b!=seen and a>0:
                seen=b; m=max(blocks,default=0)
                for s,_,_,cd in OWN[sp]:
                    k=max(1,cd//5); v=[max(blocks.get(j,0) for j in range(i,min(m,i+k))) for i in range(max(0,m-(k+1)//2+1)) if blocks.get(i,0)>0 and i<m]; us[s]=S.mean(v) if v else None
            blocks[b]=max(blocks[b],a)
            danger=h<=50 or h-max(a3,l3)<=line
            if until>t and not(danger and h<=50): continue
            aa=max(a,l3*8/3) if danger else a; best=None
            for s,sh,du,cd in OWN[sp]:
                if back[s]>t: continue
                least=45*min(1,cd/90); bar=max(least,60 if us.get(s) is None else share*us[s])
                if danger: bar=min(bar,usual_danger)
                elif h-a>low or h-max(a3,l3)>after: continue
                if aa>=bar and(not best or sh>best[1]): best=(s,sh,du,cd)
            if best:
                s,sh,du,cd=best; back[s]=t+cd*1000; until=t+du*1000; n[sp]+=1; L3.append(n3); L8.append(n8); off+=sh*n8; high+=h-n3>60; P.append((t,until))
        for ev,o in((fell,F),(dead,D)):
            for t in ev:
                if any(x-500<=t<=y+500 for x,y in P): o['under']+=1
                elif any(not any(x[0]+0<=t<x[0]+cd*1000 for x in P) for s,_,_,cd in OWN[sp][:1]): o['ready']+=1
                else: o['none']+=1
    m=sum(sec.values())/60
    return ' '.join(f"{n[s]/(sec[s]/60)/LOGS[s]:.2f}" for s in OWN)+f" | {S.mean(L3):.0f} {S.mean(L8):.0f} | off {off/m:.2f} | high {high/len(L3):.2f} | falls {F['under']}/{F['ready']}/{F['none']} deaths {D['under']}/{D['ready']}/{D['none']}"
print('specializations 71 261 262 65; line, share of the usual best, health the 8 s must leave the member under, health the 3 s must')
for line in(10,20,35):
    for share,low,after in((.7,70,999),(.7,50,999),(.7,35,999),(.7,20,999),(.7,70,75),(.7,70,60),(.7,50,60),(.9,50,60),(.7,-999,0)):
        print(f'{line:3} {share} {low:5} {after:4} :',sim(line,share,low,after))
